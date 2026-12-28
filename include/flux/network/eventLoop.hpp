#pragma once

#include "flux/core/fileDescriptor.hpp"
#include "flux/core/timerQueue.hpp"
#include "flux/network/epollPoller.hpp"

#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

namespace flux::network {

/// Single-threaded event loop driving epoll I/O, timers, and cross-thread tasks.
class EventLoop {
public:
    using EventCallback = std::function<void(uint32_t events)>;
    using Task = std::function<void()>;

    EventLoop();
    ~EventLoop();

    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    void run();
    void stop();

    bool isInLoopThread() const noexcept {
        return std::this_thread::get_id() == threadId_;
    }

    void runInLoop(Task task);
    void queueInLoop(Task task);

    bool registerChannel(int fd, uint32_t events, EventCallback cb);
    bool updateChannel(int fd, uint32_t events);
    bool removeChannel(int fd);

    core::TimerQueue::TimerId runAfter(
        core::TimerQueue::Duration delay,
        core::TimerQueue::Callback cb);
    bool cancelTimer(core::TimerQueue::TimerId id);

private:
    struct Channel {
        int fd = -1;
        uint32_t events = 0;
        EventCallback callback;
    };

    void wakeup();
    void handleWakeup();
    void processPendingTasks();

    std::thread::id threadId_;
    std::atomic<bool> running_{false};
    EpollPoller poller_;
    core::TimerQueue timerQueue_;
    core::FileDescriptor wakeupFd_;

    std::unordered_map<int, Channel> channels_;
    std::vector<epoll_event> activeEvents_;

    std::mutex tasksMutex_;
    std::vector<Task> pendingTasks_;
};

} // namespace flux::network
