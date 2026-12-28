#include "flux/network/tcpServer.hpp"

#include <sys/epoll.h>

#include <utility>

namespace flux::network {

TcpServer::TcpServer(
    EventLoop* baseLoop,
    std::string_view host,
    uint16_t port,
    size_t numReactors,
    size_t maxConnections)
    : baseLoop_(baseLoop),
      host_(host),
      port_(port),
      numReactors_(numReactors),
      maxConnections_(maxConnections) {}

TcpServer::~TcpServer() {
    stop();
}

bool TcpServer::start() {
    if (started_.exchange(true)) {
        return false;
    }

    listenSocket_ = Socket::createNonblockingTcp();
    if (!listenSocket_.valid()) {
        started_.store(false);
        return false;
    }
    listenSocket_.setReuseAddr(true);
    listenSocket_.setReusePort(true);

    if (!listenSocket_.bind(host_, port_) || !listenSocket_.listen(1024)) {
        listenSocket_.close();
        started_.store(false);
        return false;
    }

    for (size_t i = 0; i < numReactors_; ++i) {
        auto reactor = std::make_unique<WorkerReactor>();
        reactor->loop = std::make_unique<EventLoop>();
        EventLoop* rawLoop = reactor->loop.get();
        reactor->thread = std::thread([rawLoop]() { rawLoop->run(); });
        reactors_.push_back(std::move(reactor));
    }

    baseLoop_->registerChannel(
        listenSocket_.fd(),
        EPOLLIN | EPOLLET,
        [this](uint32_t events) { handleAccept(events); });

    return true;
}

void TcpServer::stop() {
    if (!started_.exchange(false)) {
        return;
    }

    if (listenSocket_.valid()) {
        baseLoop_->removeChannel(listenSocket_.fd());
        listenSocket_.close();
    }

    for (auto& [id, conn] : baseConnections_) {
        (void)id;
        conn->forceClose();
    }
    baseConnections_.clear();

    for (auto& reactor : reactors_) {
        auto* rPtr = reactor.get();
        rPtr->loop->runInLoop([rPtr]() {
            auto conns = rPtr->connections;
            for (auto& [id, conn] : conns) {
                (void)id;
                conn->forceClose();
            }
        });
        rPtr->loop->stop();
        if (rPtr->thread.joinable()) {
            rPtr->thread.join();
        }
        rPtr->connections.clear();
    }
    reactors_.clear();
}

uint16_t TcpServer::listeningPort() const {
    return listenSocket_.localPort();
}

void TcpServer::handleAccept(uint32_t) {
    while (true) {
        std::string peerIp;
        uint16_t peerPort = 0;
        Socket clientSock = listenSocket_.accept(&peerIp, &peerPort);
        if (!clientSock.valid()) {
            break;
        }

        if (activeConnections_.load(std::memory_order_relaxed) >= maxConnections_) {
            clientSock.close();
            continue;
        }

        const uint64_t connId = nextConnId_.fetch_add(1, std::memory_order_relaxed);
        activeConnections_.fetch_add(1, std::memory_order_relaxed);

        if (reactors_.empty()) {
            auto conn = std::make_shared<Connection>(
                baseLoop_, connId, std::move(clientSock), std::move(peerIp), peerPort);
            conn->setMessageCallback(onMessage_);
            conn->setCloseCallback([this](const ConnectionPtr& c) {
                activeConnections_.fetch_sub(1, std::memory_order_relaxed);
                baseConnections_.erase(c->id());
            });
            baseConnections_.emplace(connId, conn);
            conn->start();
            if (onConnect_) {
                onConnect_(conn);
            }
        } else {
            const size_t idx =
                nextReactorIdx_.fetch_add(1, std::memory_order_relaxed) % reactors_.size();
            auto* reactor = reactors_[idx].get();
            const int rawFd = clientSock.release();

            reactor->loop->queueInLoop(
                [this, reactor, idx, connId, rawFd, peerIp = std::move(peerIp), peerPort]() {
                    Socket sock{core::FileDescriptor(rawFd)};
                    auto conn = std::make_shared<Connection>(
                        reactor->loop.get(), connId, std::move(sock), peerIp, peerPort);
                    conn->setMessageCallback(onMessage_);
                    conn->setCloseCallback([this, idx](const ConnectionPtr& c) {
                        removeConnection(c, idx);
                    });
                    reactor->connections.emplace(connId, conn);
                    conn->start();
                    if (onConnect_) {
                        onConnect_(conn);
                    }
                });
        }
    }
}

void TcpServer::removeConnection(const ConnectionPtr& conn, size_t reactorIdx) {
    activeConnections_.fetch_sub(1, std::memory_order_relaxed);
    if (reactorIdx < reactors_.size()) {
        reactors_[reactorIdx]->connections.erase(conn->id());
    }
}

} // namespace flux::network
