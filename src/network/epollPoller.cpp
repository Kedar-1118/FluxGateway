#include "flux/network/epollPoller.hpp"

#include <cerrno>
#include <stdexcept>

namespace flux::network {

EpollPoller::EpollPoller() : epollFd_(::epoll_create1(EPOLL_CLOEXEC)) {
    if (!epollFd_.valid()) {
        throw std::runtime_error("epoll_create1 failed");
    }
}

bool EpollPoller::add(int fd, uint32_t events, void* userData) {
    epoll_event ev{};
    ev.events = events;
    ev.data.ptr = userData;
    return ::epoll_ctl(epollFd_.get(), EPOLL_CTL_ADD, fd, &ev) == 0;
}

bool EpollPoller::modify(int fd, uint32_t events, void* userData) {
    epoll_event ev{};
    ev.events = events;
    ev.data.ptr = userData;
    return ::epoll_ctl(epollFd_.get(), EPOLL_CTL_MOD, fd, &ev) == 0;
}

bool EpollPoller::remove(int fd) {
    return ::epoll_ctl(epollFd_.get(), EPOLL_CTL_DEL, fd, nullptr) == 0;
}

int EpollPoller::poll(std::vector<epoll_event>& outEvents, int timeoutMs) {
    const int count = ::epoll_wait(
        epollFd_.get(),
        outEvents.data(),
        static_cast<int>(outEvents.size()),
        timeoutMs);

    if (count < 0 && errno == EINTR) {
        return 0;
    }
    if (count > 0 && static_cast<size_t>(count) == outEvents.size()) {
        outEvents.resize(outEvents.size() * 2);
    }
    return count;
}

} // namespace flux::network
