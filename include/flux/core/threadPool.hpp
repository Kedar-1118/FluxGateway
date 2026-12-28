#pragma once

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <queue>
#include <thread>
#include <type_traits>
#include <vector>

namespace flux::core {

/// Fixed-size worker thread pool with a bounded task queue and graceful shutdown.
class ThreadPool {
public:
    ThreadPool(size_t numThreads, size_t maxQueueSize);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;
    ThreadPool(ThreadPool&&) = delete;
    ThreadPool& operator=(ThreadPool&&) = delete;

    /// Enqueues a void task; returns false if the queue is full or pool is stopped.
    bool trySubmit(std::function<void()> task);

    /// Enqueues a callable returning R; returns std::nullopt if rejected.
    template <typename F, typename... Args>
    auto submit(F&& f, Args&&... args)
        -> std::optional<std::future<std::invoke_result_t<F, Args...>>> {
        using ReturnType = std::invoke_result_t<F, Args...>;

        auto packaged = std::make_shared<std::packaged_task<ReturnType()>>(
            [fn = std::forward<F>(f),
             ... capturedArgs = std::forward<Args>(args)]() mutable {
                return std::invoke(std::move(fn), std::move(capturedArgs)...);
            });

        std::future<ReturnType> fut = packaged->get_future();
        if (!trySubmit([packaged = std::move(packaged)]() { (*packaged)(); })) {
            return std::nullopt;
        }
        return fut;
    }

    /// Stops accepting new tasks and waits for all queued tasks to complete.
    void shutdown();

    size_t workerCount() const noexcept { return workers_.size(); }
    size_t queueCapacity() const noexcept { return maxQueueSize_; }
    size_t pendingTasks() const;
    uint64_t completedTasks() const noexcept {
        return completedTasks_.load(std::memory_order_relaxed);
    }
    uint64_t rejectedTasks() const noexcept {
        return rejectedTasks_.load(std::memory_order_relaxed);
    }

private:
    void workerLoop();

    size_t maxQueueSize_;
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> queue_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    bool stopping_ = false;
    std::atomic<uint64_t> completedTasks_{0};
    std::atomic<uint64_t> rejectedTasks_{0};
};

} // namespace flux::core
