#include "flux/core/threadPool.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

int main() {
    using flux::core::ThreadPool;

    ThreadPool pool(4, 16);
    assert(pool.workerCount() == 4);
    assert(pool.queueCapacity() == 16);

    // Submit tasks returning futures
    std::vector<std::future<int>> futures;
    for (int i = 0; i < 10; ++i) {
        auto fut = pool.submit([i]() { return i * i; });
        assert(fut.has_value());
        futures.push_back(std::move(*fut));
    }

    for (int i = 0; i < 10; ++i) {
        assert(futures[static_cast<size_t>(i)].get() == i * i);
    }

    // Exception propagation via future
    auto badFut = pool.submit([]() -> int {
        throw std::runtime_error("boom");
    });
    assert(badFut.has_value());
    bool caught = false;
    try {
        badFut->get();
    } catch (const std::runtime_error&) {
        caught = true;
    }
    assert(caught);

    // Bounded queue rejection
    ThreadPool tiny(1, 2);
    std::atomic<bool> started{false};
    std::atomic<bool> release{false};
    assert(tiny.trySubmit([&]() {
        started.store(true);
        while (!release.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }));
    while (!started.load()) {
        std::this_thread::yield();
    }
    assert(tiny.trySubmit([]() {}));
    assert(tiny.trySubmit([]() {}));
    // Queue is now full (1 running + 2 queued)
    bool rejected = !tiny.trySubmit([]() {});
    assert(rejected);
    assert(tiny.rejectedTasks() >= 1);

    release.store(true);
    tiny.shutdown();
    pool.shutdown();

    std::cout << "threadPoolTest passed\n";
    return 0;
}
