#include "flux/core/timerQueue.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace flux::core {

TimerQueue::TimerQueue(ClockFn clockFn) : clockFn_(std::move(clockFn)) {}

TimerQueue::TimerId TimerQueue::scheduleAfter(Duration delay, Callback cb) {
    return scheduleAt(clockFn_() + delay, std::move(cb));
}

TimerQueue::TimerId TimerQueue::scheduleAt(TimePoint expiry, Callback cb) {
    const TimerId id = nextId_++;
    activeIds_.insert(id);
    heap_.push(Entry{expiry, id, std::move(cb)});
    return id;
}

bool TimerQueue::cancel(TimerId id) {
    return activeIds_.erase(id) > 0;
}

size_t TimerQueue::processExpired() {
    const TimePoint now = clockFn_();
    size_t fired = 0;

    while (!heap_.empty()) {
        pruneCancelledTop();
        if (heap_.empty()) {
            break;
        }
        if (heap_.top().expiry > now) {
            break;
        }
        Entry entry = heap_.top();
        heap_.pop();
        if (activeIds_.erase(entry.id) == 0) {
            continue;
        }
        if (entry.callback) {
            entry.callback();
        }
        ++fired;
    }

    return fired;
}

int TimerQueue::nextExpiryMs() const {
    pruneCancelledTop();
    if (heap_.empty()) {
        return -1;
    }
    const TimePoint now = clockFn_();
    const TimePoint next = heap_.top().expiry;
    if (next <= now) {
        return 0;
    }
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(next - now).count();
    constexpr auto kMaxInt = static_cast<long long>(std::numeric_limits<int>::max());
    return static_cast<int>(std::min<long long>(ms, kMaxInt));
}

void TimerQueue::pruneCancelledTop() const {
    while (!heap_.empty() && activeIds_.find(heap_.top().id) == activeIds_.end()) {
        heap_.pop();
    }
}

} // namespace flux::core
