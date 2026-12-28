#include "flux/core/threadPool.hpp"

#include <stdexcept>

namespace flux::core {

ThreadPool::ThreadPool(size_t numThreads, size_t maxQueueSize)
    : maxQueueSize_(maxQueueSize) {
    if (numThreads == 0) {
        throw std::invalid_argument("ThreadPool requires at least 1 worker thread");
    }
    if (maxQueueSize == 0) {
        throw std::invalid_argument("ThreadPool maxQueueSize must be > 0");
    }
    workers_.reserve(numThreads);
    for (size_t i = 0; i < numThreads; ++i) {
        workers_.emplace_back([this]() { workerLoop(); });
    }
}

ThreadPool::~ThreadPool() {
    shutdown();
}

bool ThreadPool::trySubmit(std::function<void()> task) {
    if (!task) {
        return false;
    }
    {
        std::lock_guard lock(mutex_);
        if (stopping_ || queue_.size() >= maxQueueSize_) {
            rejectedTasks_.fetch_add(1, std::memory_order_relaxed);
            return false;
        }
        queue_.push(std::move(task));
    }
    cv_.notify_one();
    return true;
}

void ThreadPool::shutdown() {
    {
        std::lock_guard lock(mutex_);
        if (stopping_) {
            return;
        }
        stopping_ = true;
    }
    cv_.notify_all();
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

size_t ThreadPool::pendingTasks() const {
    std::lock_guard lock(mutex_);
    return queue_.size();
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock lock(mutex_);
            cv_.wait(lock, [this]() { return stopping_ || !queue_.empty(); });
            if (stopping_ && queue_.empty()) {
                return;
            }
            task = std::move(queue_.front());
            queue_.pop();
        }
        try {
            task();
        } catch (...) {
            // Isolate worker threads from uncaught task exceptions.
        }
        completedTasks_.fetch_add(1, std::memory_order_relaxed);
    }
}

} // namespace flux::core
