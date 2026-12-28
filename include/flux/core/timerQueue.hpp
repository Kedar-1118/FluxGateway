#pragma once

#include <chrono>
#include <cstdint>
#include <functional>
#include <queue>
#include <unordered_set>
#include <vector>

namespace flux::core {

/// Min-heap timer scheduler with O(1) cancellation and injectable clock for testing.
class TimerQueue {
public:
    using Clock = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;
    using Duration = Clock::duration;
    using ClockFn = std::function<TimePoint()>;
    using Callback = std::function<void()>;
    using TimerId = uint64_t;

    explicit TimerQueue(ClockFn clockFn = []() { return Clock::now(); });

    TimerId scheduleAfter(Duration delay, Callback cb);
    TimerId scheduleAt(TimePoint expiry, Callback cb);

    /// Cancels a pending timer. Returns true if the timer was active.
    bool cancel(TimerId id);

    /// Fires all timers whose expiry <= now. Returns count of fired timers.
    size_t processExpired();

    /// Returns milliseconds until next active timer, or -1 if no active timers.
    int nextExpiryMs() const;

    size_t activeCount() const noexcept { return activeIds_.size(); }

private:
    struct Entry {
        TimePoint expiry;
        TimerId id;
        Callback callback;

        bool operator>(const Entry& other) const noexcept {
            if (expiry != other.expiry) {
                return expiry > other.expiry;
            }
            return id > other.id;
        }
    };

    void pruneCancelledTop() const;

    ClockFn clockFn_;
    TimerId nextId_ = 1;
    mutable std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> heap_;
    std::unordered_set<TimerId> activeIds_;
};

} // namespace flux::core
