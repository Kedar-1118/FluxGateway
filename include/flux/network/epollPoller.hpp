#pragma once

#include "flux/core/fileDescriptor.hpp"

#include <cstdint>
#include <sys/epoll.h>
#include <vector>

namespace flux::network {

/// Linux epoll wrapper for I/O readiness multiplexing.
class EpollPoller {
public:
    EpollPoller();

    EpollPoller(const EpollPoller&) = delete;
    EpollPoller& operator=(const EpollPoller&) = delete;

    bool add(int fd, uint32_t events, void* userData);
    bool modify(int fd, uint32_t events, void* userData);
    bool remove(int fd);

    /// Polls for ready events up to timeoutMs (-1 = block indefinitely).
    int poll(std::vector<epoll_event>& outEvents, int timeoutMs);

private:
    core::FileDescriptor epollFd_;
};

} // namespace flux::network
