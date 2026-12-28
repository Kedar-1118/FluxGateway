#include "flux/core/timerQueue.hpp"

#include <cassert>
#include <chrono>
#include <iostream>
#include <vector>

int main() {
    using namespace std::chrono_literals;
    using flux::core::TimerQueue;

    auto now = TimerQueue::TimePoint{1000ms};
    TimerQueue tq([&now]() { return now; });

    assert(tq.nextExpiryMs() == -1);

    std::vector<int> fired;
    tq.scheduleAfter(300ms, [&]() { fired.push_back(3); });
    auto id2 = tq.scheduleAfter(200ms, [&]() { fired.push_back(2); });
    tq.scheduleAfter(100ms, [&]() { fired.push_back(1); });

    assert(tq.activeCount() == 3);
    assert(tq.nextExpiryMs() == 100);

    // Cancel middle timer
    assert(tq.cancel(id2));
    assert(!tq.cancel(id2));
    assert(tq.activeCount() == 2);

    // Advance 50ms -> nothing fires
    now += 50ms;
    assert(tq.nextExpiryMs() == 50);
    assert(tq.processExpired() == 0);

    // Advance 100ms -> timer 1 fires
    now += 100ms;
    assert(tq.processExpired() == 1);
    assert(fired.size() == 1 && fired[0] == 1);

    // Advance 200ms -> timer 3 fires, timer 2 was cancelled
    now += 200ms;
    assert(tq.processExpired() == 1);
    assert(fired.size() == 2 && fired[1] == 3);
    assert(tq.nextExpiryMs() == -1);

    std::cout << "timerQueueTest passed\n";
    return 0;
}
