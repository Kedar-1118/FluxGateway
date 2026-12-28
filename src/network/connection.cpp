#include "flux/network/connection.hpp"
#include "flux/network/eventLoop.hpp"

#include <sys/epoll.h>
#include <sys/socket.h>

#include <cerrno>
#include <string>

namespace flux::network {

Connection::Connection(
    EventLoop* loop,
    uint64_t id,
    Socket socket,
    std::string peerIp,
    uint16_t peerPort)
    : loop_(loop),
      id_(id),
      socket_(std::move(socket)),
      peerIp_(std::move(peerIp)),
      peerPort_(peerPort) {
    socket_.setTcpNoDelay(true);
}

Connection::~Connection() {
    if (state_ != State::Disconnected && socket_.valid()) {
        loop_->removeChannel(socket_.fd());
        socket_.close();
    }
}

void Connection::start() {
    currentEvents_ = EPOLLIN | EPOLLET | EPOLLRDHUP;
    auto self = shared_from_this();
    loop_->registerChannel(socket_.fd(), currentEvents_, [self](uint32_t events) {
        self->handleEvent(events);
    });
}

void Connection::send(std::string_view data) {
    send(std::span<const char>(data.data(), data.size()));
}

void Connection::send(std::span<const char> data) {
    if (state_ != State::Connected || data.empty()) {
        return;
    }
    if (loop_->isInLoopThread()) {
        sendInLoop(data.data(), data.size());
    } else {
        auto self = shared_from_this();
        std::string copy(data.data(), data.size());
        loop_->queueInLoop([self, copy = std::move(copy)]() {
            if (self->state_ == State::Connected) {
                self->sendInLoop(copy.data(), copy.size());
            }
        });
    }
}

void Connection::sendInLoop(const char* data, size_t size) {
    ssize_t sent = 0;
    size_t remaining = size;
    bool faultError = false;

    if ((currentEvents_ & EPOLLOUT) == 0 && outputBuffer_.empty()) {
        sent = ::send(socket_.fd(), data, size, MSG_NOSIGNAL);
        if (sent >= 0) {
            remaining = size - static_cast<size_t>(sent);
        } else {
            sent = 0;
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                if (errno == EPIPE || errno == ECONNRESET) {
                    faultError = true;
                }
            }
        }
    }

    if (!faultError && remaining > 0) {
        outputBuffer_.append(data + sent, remaining);
        if ((currentEvents_ & EPOLLOUT) == 0) {
            currentEvents_ |= EPOLLOUT;
            loop_->updateChannel(socket_.fd(), currentEvents_);
        }
    }

    if (faultError) {
        handleClose();
    }
}

void Connection::shutdown() {
    auto self = shared_from_this();
    loop_->runInLoop([self]() {
        if (self->state_ == State::Connected) {
            self->state_ = State::Disconnecting;
            if ((self->currentEvents_ & EPOLLOUT) == 0) {
                ::shutdown(self->socket_.fd(), SHUT_WR);
            }
        }
    });
}

void Connection::forceClose() {
    auto self = shared_from_this();
    loop_->runInLoop([self]() {
        if (self->state_ != State::Disconnected) {
            self->handleClose();
        }
    });
}

void Connection::handleEvent(uint32_t events) {
    auto guard = shared_from_this();
    if ((events & EPOLLERR) != 0) {
        handleClose();
        return;
    }
    if ((events & EPOLLIN) != 0) {
        handleRead();
    }
    if (state_ != State::Disconnected && (events & EPOLLOUT) != 0) {
        handleWrite();
    }
    if (state_ != State::Disconnected && (events & (EPOLLHUP | EPOLLRDHUP)) != 0) {
        handleClose();
    }
}

void Connection::handleRead() {
    char temp[8192];
    while (true) {
        const ssize_t n = ::recv(socket_.fd(), temp, sizeof(temp), 0);
        if (n > 0) {
            inputBuffer_.append(temp, static_cast<size_t>(n));
        } else if (n == 0) {
            handleClose();
            return;
        } else {
            if (errno == EINTR) {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                break;
            }
            handleClose();
            return;
        }
    }

    if (!inputBuffer_.empty() && onMessage_) {
        onMessage_(shared_from_this(), inputBuffer_);
    }
}

void Connection::handleWrite() {
    while (!outputBuffer_.empty()) {
        const auto view = outputBuffer_.readable();
        const ssize_t n = ::send(socket_.fd(), view.data(), view.size(), MSG_NOSIGNAL);
        if (n > 0) {
            outputBuffer_.consume(static_cast<size_t>(n));
        } else {
            if (errno == EINTR) {
                continue;
            }
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                return;
            }
            handleClose();
            return;
        }
    }

    if (outputBuffer_.empty()) {
        currentEvents_ &= ~static_cast<uint32_t>(EPOLLOUT);
        loop_->updateChannel(socket_.fd(), currentEvents_);
        if (state_ == State::Disconnecting) {
            ::shutdown(socket_.fd(), SHUT_WR);
        }
    }
}

void Connection::handleClose() {
    if (state_ == State::Disconnected) {
        return;
    }
    state_ = State::Disconnected;
    auto self = shared_from_this();
    loop_->removeChannel(socket_.fd());
    socket_.close();
    if (onClose_) {
        onClose_(self);
    }
}

} // namespace flux::network
