#include "flux/network/eventLoop.hpp"

#include <sys/epoll.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <stdexcept>

namespace flux::network {

EventLoop::EventLoop()
    : threadId_(std::this_thread::get_id()),
      wakeupFd_(::eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)),
      activeEvents_(128) {
    if (!wakeupFd_.valid()) {
        throw std::runtime_error("eventfd failed");
    }
    registerChannel(wakeupFd_.get(), EPOLLIN | EPOLLET, [this](uint32_t) {
        handleWakeup();
    });
}

EventLoop::~EventLoop() {
    stop();
    if (wakeupFd_.valid()) {
        removeChannel(wakeupFd_.get());
    }
}

void EventLoop::run() {
    threadId_ = std::this_thread::get_id();
    running_.store(true, std::memory_order_release);

    while (running_.load(std::memory_order_acquire)) {
        const int timeoutMs = timerQueue_.nextExpiryMs();
        const int count = poller_.poll(activeEvents_, timeoutMs);

        if (count < 0) {
            break;
        }

        for (int i = 0; i < count; ++i) {
            auto* ch = static_cast<Channel*>(activeEvents_[static_cast<size_t>(i)].data.ptr);
            if (ch != nullptr && ch->callback) {
                ch->callback(activeEvents_[static_cast<size_t>(i)].events);
            }
        }

        timerQueue_.processExpired();
        processPendingTasks();
    }
}

void EventLoop::stop() {
    const bool wasRunning = running_.exchange(false, std::memory_order_acq_rel);
    if (wasRunning) {
        wakeup();
    }
}

void EventLoop::runInLoop(Task task) {
    if (isInLoopThread()) {
        task();
    } else {
        queueInLoop(std::move(task));
    }
}

void EventLoop::queueInLoop(Task task) {
    {
        std::lock_guard lock(tasksMutex_);
        pendingTasks_.push_back(std::move(task));
    }
    wakeup();
}

bool EventLoop::registerChannel(int fd, uint32_t events, EventCallback cb) {
    auto [it, inserted] = channels_.emplace(fd, Channel{fd, events, std::move(cb)});
    if (!inserted) {
        return false;
    }
    if (!poller_.add(fd, events, &it->second)) {
        channels_.erase(it);
        return false;
    }
    return true;
}

bool EventLoop::updateChannel(int fd, uint32_t events) {
    auto it = channels_.find(fd);
    if (it == channels_.end()) {
        return false;
    }
    it->second.events = events;
    return poller_.modify(fd, events, &it->second);
}

bool EventLoop::removeChannel(int fd) {
    auto it = channels_.find(fd);
    if (it == channels_.end()) {
        return false;
    }
    const bool ok = poller_.remove(fd);
    channels_.erase(it);
    return ok;
}

core::TimerQueue::TimerId EventLoop::runAfter(
    core::TimerQueue::Duration delay,
    core::TimerQueue::Callback cb) {
    return timerQueue_.scheduleAfter(delay, std::move(cb));
}

bool EventLoop::cancelTimer(core::TimerQueue::TimerId id) {
    return timerQueue_.cancel(id);
}

void EventLoop::wakeup() {
    uint64_t one = 1;
    const ssize_t n = ::write(wakeupFd_.get(), &one, sizeof(one));
    (void)n;
}

void EventLoop::handleWakeup() {
    uint64_t val = 0;
    while (::read(wakeupFd_.get(), &val, sizeof(val)) > 0) {
    }
}

void EventLoop::processPendingTasks() {
    std::vector<Task> tasks;
    {
        std::lock_guard lock(tasksMutex_);
        tasks.swap(pendingTasks_);
    }
    for (auto& task : tasks) {
        if (task) {
            task();
        }
    }
}

} // namespace flux::network
