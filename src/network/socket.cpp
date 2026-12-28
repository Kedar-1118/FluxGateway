#include "flux/network/socket.hpp"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <string>

namespace flux::network {

Socket Socket::createNonblockingTcp() {
    int fd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    return Socket(core::FileDescriptor(fd));
}

void Socket::setReuseAddr(bool on) {
    int opt = on ? 1 : 0;
    ::setsockopt(fd_.get(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
}

void Socket::setReusePort(bool on) {
    int opt = on ? 1 : 0;
    ::setsockopt(fd_.get(), SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
}

void Socket::setTcpNoDelay(bool on) {
    int opt = on ? 1 : 0;
    ::setsockopt(fd_.get(), IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
}

void Socket::setNonBlocking(bool on) {
    int flags = ::fcntl(fd_.get(), F_GETFL, 0);
    if (flags < 0) {
        return;
    }
    if (on) {
        flags |= O_NONBLOCK;
    } else {
        flags &= ~O_NONBLOCK;
    }
    ::fcntl(fd_.get(), F_SETFL, flags);
}

bool Socket::bind(std::string_view host, uint16_t port) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    if (host.empty() || host == "0.0.0.0") {
        addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        std::string hostStr(host);
        if (::inet_pton(AF_INET, hostStr.c_str(), &addr.sin_addr) <= 0) {
            return false;
        }
    }

    return ::bind(fd_.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0;
}

bool Socket::listen(int backlog) {
    return ::listen(fd_.get(), backlog) == 0;
}

Socket Socket::accept(std::string* peerIp, uint16_t* peerPort) {
    sockaddr_in peerAddr{};
    socklen_t len = sizeof(peerAddr);
    int clientFd = ::accept4(
        fd_.get(),
        reinterpret_cast<sockaddr*>(&peerAddr),
        &len,
        SOCK_NONBLOCK | SOCK_CLOEXEC);

    if (clientFd < 0) {
        return Socket();
    }

    if (peerIp != nullptr) {
        char buf[INET_ADDRSTRLEN]{};
        if (::inet_ntop(AF_INET, &peerAddr.sin_addr, buf, sizeof(buf)) != nullptr) {
            *peerIp = buf;
        }
    }
    if (peerPort != nullptr) {
        *peerPort = ntohs(peerAddr.sin_port);
    }

    return Socket(core::FileDescriptor(clientFd));
}

uint16_t Socket::localPort() const {
    sockaddr_in addr{};
    socklen_t len = sizeof(addr);
    if (::getsockname(fd_.get(), reinterpret_cast<sockaddr*>(&addr), &len) == 0) {
        return ntohs(addr.sin_port);
    }
    return 0;
}

} // namespace flux::network
