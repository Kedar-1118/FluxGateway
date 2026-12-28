#pragma once

#include "flux/core/fileDescriptor.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace flux::network {

/// RAII wrapper for a POSIX TCP socket.
class Socket {
public:
    Socket() = default;
    explicit Socket(core::FileDescriptor fd) noexcept : fd_(std::move(fd)) {}

    static Socket createNonblockingTcp();

    void setReuseAddr(bool on);
    void setReusePort(bool on);
    void setTcpNoDelay(bool on);
    void setNonBlocking(bool on);

    bool bind(std::string_view host, uint16_t port);
    bool listen(int backlog = 1024);

    /// Accepts a nonblocking connection; returns invalid Socket on EAGAIN/error.
    Socket accept(std::string* peerIp = nullptr, uint16_t* peerPort = nullptr);

    uint16_t localPort() const;

    int fd() const noexcept { return fd_.get(); }
    bool valid() const noexcept { return fd_.valid(); }
    int release() noexcept { return fd_.release(); }
    void close() noexcept { fd_.reset(); }

private:
    core::FileDescriptor fd_;
};

} // namespace flux::network
