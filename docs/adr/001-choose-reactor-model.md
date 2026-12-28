# ADR 001: Multi-Reactor `epoll` Architecture

## Status
Accepted

## Context
FluxGateway must handle thousands of concurrent client connections with low tail latency and bounded memory. Traditional blocking concurrency models have structural bottlenecks:
1. **Sequential server:** One slow client blocks all other clients.
2. **Thread-per-connection:** High memory overhead (thread stack) and kernel context-switching contention under thousands of concurrent connections.
3. **Blocking thread pool:** Bounds thread count, but slow or idle keep-alive sockets still occupy worker threads.

## Decision
Use an **event-driven multi-reactor architecture** built on Linux `epoll` (edge-triggered `EPOLLET`) and nonblocking sockets (`accept4` with `SOCK_NONBLOCK | SOCK_CLOEXEC`):
- A base `EventLoop` accepts incoming connections on the listening socket.
- Accepted connections are distributed round-robin to $N$ worker `EventLoop` threads via `eventfd` wakeup queues.
- Each `Connection` is strictly owned by a single `EventLoop` thread, eliminating per-connection mutexes on the hot I/O path.
- `TimerQueue` (min-heap with `steady_clock`) and cross-thread task queues run on each reactor loop.

## Alternatives Considered
- **Single-reactor `epoll`:** Simpler, but cannot scale across multiple CPU cores.
- **`SO_REUSEPORT` multi-acceptor:** Allows each reactor to `accept()` directly; deferred as a later benchmark comparison against the dedicated acceptor.
- **Boost.Asio:** Mature abstraction, but implementing our own `EpollPoller` + `EventLoop` gives full control over connection ownership, timers, and zero-overhead understanding of Linux I/O internals.

## Consequences
- **Positive:** Lock-free per-connection state, $O(1)$ readiness dispatch, predictable memory growth with bounded buffers, and clean horizontal scaling across cores.
- **Negative:** Requires careful nonblocking partial read/write state management, `EAGAIN` draining for edge-triggered `epoll`, and cross-thread `queueInLoop()` marshaling when interacting with a connection from another thread.
