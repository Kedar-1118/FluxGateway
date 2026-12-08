# FluxGateway — High-Performance API Gateway in C++

A complete project guide for building a high-performance, multithreaded, distributed API gateway and reverse proxy from scratch using modern C++.

The objective is to build a simplified alternative to Nginx, Envoy and Kong, implementing their fundamental mechanisms yourself rather than simply configuring existing infrastructure.

This project will allow you to demonstrate advanced C++, low-level design, high-level design, networking, distributed systems, concurrency, security and performance engineering in a single project.

---

## 1. Project overview

| Attribute | Description |
| :--- | :--- |
| **Project name** | FluxGateway |
| **Project category** | Infrastructure and systems engineering |
| **Primary language** | C++20 / C++23 |
| **Target platform** | Linux / WSL2 |
| **Architecture** | Event-driven, modular, distributed |
| **Communication** | TCP, HTTP/1.1, HTTPS, gRPC for control plane |
| **Deployment** | Bare metal, Docker, distributed cluster |
| **Difficulty** | Intermediate to advanced |
| **Suggested duration** | 12–16 weeks |
| **Target roles** | Software Engineer, C++ Developer, Infrastructure Engineer, Systems Engineer |

> The duration is an approximate development roadmap for a solo developer, not a guaranteed completion schedule.

### 1.1 Problem statement

Consider a microservices application containing authentication, payment, inventory, notification and user management services.

Without an API gateway, clients communicate directly with individual services. Each service must independently handle authentication, rate limiting, connection management, monitoring and other cross-cutting concerns.

An API gateway centralizes these responsibilities and provides a single entry point into the system.

### 1.2 Final product capabilities

By the end of the project, FluxGateway should be able to:

- Accept thousands of concurrent client connections.
- Route HTTP requests to appropriate backend services.
- Distribute traffic across multiple backend instances.
- Detect unhealthy services and automatically reroute traffic.
- Authenticate and authorize incoming requests.
- Enforce configurable rate limits.
- Cache eligible backend responses.
- Reuse upstream TCP connections.
- Prevent cascading failures using circuit breakers.
- Support TLS-encrypted connections.
- Reload configuration without restarting.
- Collect metrics, logs and distributed traces.
- Operate as a horizontally scalable cluster of gateway instances.

> These are engineering objectives. Actual throughput and concurrency limits must be established through benchmarking.

---

## 2. Prerequisites and learning roadmap

Since you already know C++ fundamentals, DSA, operating systems, computer networks and backend development, you can skip basic programming and focus on systems-level implementation.

### 2.1 Advanced C++

| Topic | Application in FluxGateway |
| :--- | :--- |
| RAII | Socket and file descriptor management |
| Smart pointers | Connection and request lifecycle |
| Move semantics | Transferring buffers without unnecessary copies |
| Rule of Five | Resource-owning classes |
| Templates | Generic middleware and object pools |
| Lambda expressions | Event handlers and callbacks |
| `std::span` | Non-owning access to network buffers |
| `std::string_view` | HTTP parsing with reduced copying |
| `std::optional` | Optional routing results |
| `std::variant` | Representing different event types |
| `std::expected` (C++23) | Structured error handling |
| Coroutines | Asynchronous network operations |
| Custom allocators | Memory optimization |
| Atomic operations | Concurrent counters and state |
| C++ memory model | Safe multithreaded execution |

### 2.2 Operating systems

Study the following concepts from an implementation perspective:

- User space and kernel space.
- System calls and context switching.
- Processes and threads.
- Virtual memory and memory mapping.
- File descriptors.
- Blocking and nonblocking I/O.
- I/O multiplexing: `select`, `poll`, `epoll`.
- Thread scheduling and CPU affinity.
- Signals and graceful process termination.
- Kernel socket buffers.
- Zero-copy techniques.
- Cache locality and false sharing.

### 2.3 Computer networking

| Topic | Priority |
| :--- | :--- |
| TCP/IP fundamentals | Essential |
| TCP three-way handshake | Essential |
| Socket programming | Essential |
| TCP flow and congestion control | High |
| DNS resolution | High |
| HTTP/1.1 | Essential |
| HTTP persistent connections | Essential |
| Chunked transfer encoding | Essential |
| TLS handshake | High |
| HTTP/2 multiplexing | Advanced |
| HTTP/3 and QUIC | Optional |
| WebSocket protocol | Advanced |

### 2.4 System design concepts

You will implement rather than merely study the following concepts:

| Concept | Implementation |
| :--- | :--- |
| Horizontal scaling | Multiple gateway instances |
| Vertical scaling | Multi-core event loops |
| Load balancing | Backend selection strategies |
| Caching | LRU and TTL-based response cache |
| Rate limiting | Token bucket and sliding window |
| Fault tolerance | Health checks and failover |
| Backpressure | Bounded buffers and queues |
| Distributed coordination | Configuration control plane |
| Consistency | Versioned configuration |
| Availability | Redundant gateway instances |
| Observability | Metrics, logs and traces |
| Security | Authentication, TLS and access control |
| Service discovery | Static, DNS and registry-based discovery |
| Resilience | Timeouts, retry budgets and circuit breakers |

---

## 3. Complete system architecture

### 3.1 High-level architecture

Final architecture of FluxGateway. The control plane distributes configuration to the data plane; observability receives runtime telemetry.

### 3.2 Data plane vs control plane

This separation is one of the most important design decisions in your project.

#### Data plane

Processes actual client traffic:

- TCP connections
- HTTP parsing
- Request routing
- Load balancing
- Authentication
- Rate limiting
- Caching
- Response forwarding

#### Control plane

Controls gateway behaviour:

- Route configuration
- Service discovery
- Policy updates
- Certificate configuration
- Cluster membership
- Configuration versioning
- Deployment management

The data plane must continue serving requests using its last valid configuration even if the control plane becomes unavailable. This removes the control plane from the critical request-processing path.

### 3.3 Request lifecycle

Every stage must support controlled failure, cancellation and resource cleanup. A cache hit or rejected request bypasses upstream forwarding but still generates appropriate telemetry.

---

## 4. Technology stack

| Component | Technology |
| :--- | :--- |
| Core implementation | C++20 |
| Build system | CMake + Ninja |
| Development environment | Linux / WSL2 Ubuntu |
| Low-level networking | POSIX sockets |
| I/O multiplexing | `epoll` |
| Alternative networking abstraction | Boost.Asio |
| HTTP reference implementation | Boost.Beast |
| TLS | OpenSSL |
| Configuration | `yaml-cpp` |
| JSON | `nlohmann/json` |
| Logging | `spdlog` |
| Control plane RPC | gRPC + Protobuf |
| Authentication | `jwt-cpp` / OpenSSL |
| Distributed state (optional) | etcd / Redis |
| Testing | GoogleTest |
| Fuzz testing | libFuzzer |
| Benchmarking | Google Benchmark, `wrk`, `k6` |
| Profiling | `perf`, Valgrind, `heaptrack` |
| Memory diagnostics | ASan, TSan, UBSan |
| Metrics | `prometheus-cpp` |
| Tracing | OpenTelemetry |
| Monitoring dashboard | Grafana |
| Containerization | Docker + Docker Compose |
| CI/CD | GitHub Actions |
| Optional frontend | React or Angular |

### What should you implement from scratch?

| Implement yourself | Use established libraries |
| :--- | :--- |
| Event loop | Cryptography |
| Socket lifecycle management | TLS implementation |
| Thread pool | YAML/JSON parsing |
| Educational HTTP parser | JWT signature verification |
| Routing engine | Protobuf serialization |
| Load balancing algorithms | Logging |
| Rate limiter | Testing infrastructure |
| Cache and eviction algorithms | Metrics export |
| Connection pool | Production-grade HTTP parsing |
| Circuit breaker | Certificate parsing |
| Configuration distribution logic | Distributed consensus service |

I recommend implementing a basic HTTP parser yourself to understand protocol internals, and then using a hardened parser such as Boost.Beast for the deployment-oriented version. Beast provides HTTP/1 and WebSocket primitives on top of Boost.Asio's asynchronous networking model. *(Source: boost.org)*

> **Important:** Do not implement your own cryptographic algorithms for this project.

---

## 5. Project directory structure

Use a modular architecture rather than putting all networking and gateway logic inside one server class.

```text
FluxGateway/
│
├── CMakeLists.txt
├── CMakePresets.json
├── README.md
├── LICENSE
├── Dockerfile
├── docker-compose.yml
│
├── apps/
│   ├── gateway/
│   │   └── main.cpp
│   ├── control-plane/
│   │   └── main.cpp
│   └── fluxctl/
│       └── main.cpp
│
├── include/flux/
│   ├── core/
│   ├── network/
│   ├── http/
│   ├── tls/
│   ├── routing/
│   ├── upstream/
│   ├── loadbalancer/
│   ├── middleware/
│   ├── ratelimit/
│   ├── cache/
│   ├── resilience/
│   ├── discovery/
│   ├── security/
│   ├── config/
│   ├── telemetry/
│   └── control/
│
├── src/
│   ├── core/
│   │   ├── threadPool.cpp
│   │   ├── memoryPool.cpp
│   │   └── timerQueue.cpp
│   │
│   ├── network/
│   │   ├── socket.cpp
│   │   ├── tcpServer.cpp
│   │   ├── eventLoop.cpp
│   │   ├── epollPoller.cpp
│   │   ├── connection.cpp
│   │   └── buffer.cpp
│   │
│   ├── http/
│   │   ├── httpRequest.cpp
│   │   ├── httpResponse.cpp
│   │   ├── httpParser.cpp
│   │   └── httpSerializer.cpp
│   │
│   ├── routing/
│   │   ├── router.cpp
│   │   ├── route.cpp
│   │   └── routeTrie.cpp
│   │
│   ├── upstream/
│   │   ├── upstream.cpp
│   │   ├── upstreamCluster.cpp
│   │   ├── connectionPool.cpp
│   │   └── healthChecker.cpp
│   │
│   ├── loadbalancer/
│   │   ├── roundRobin.cpp
│   │   ├── weightedRoundRobin.cpp
│   │   ├── leastConnections.cpp
│   │   └── consistentHash.cpp
│   │
│   ├── ratelimit/
│   │   ├── tokenBucket.cpp
│   │   ├── slidingWindow.cpp
│   │   └── distributedLimiter.cpp
│   │
│   ├── cache/
│   │   ├── lruCache.cpp
│   │   └── responseCache.cpp
│   │
│   ├── resilience/
│   │   ├── circuitBreaker.cpp
│   │   ├── retryPolicy.cpp
│   │   └── timeoutManager.cpp
│   │
│   ├── middleware/
│   ├── discovery/
│   ├── security/
│   ├── tls/
│   ├── config/
│   ├── telemetry/
│   └── control/
│
├── proto/
│   └── controlPlane.proto
│
├── configs/
│   ├── gateway.yaml
│   └── cluster.yaml
│
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── concurrency/
│   ├── fuzz/
│   └── failure/
│
├── benchmarks/
├── scripts/
├── examples/
│   └── backend-services/
│
├── deployments/
│   ├── docker/
│   └── kubernetes/
│
├── dashboard/
│
└── docs/
    ├── ARCHITECTURE.md
    ├── LOW_LEVEL_DESIGN.md
    ├── NETWORKING.md
    ├── SECURITY.md
    ├── BENCHMARKS.md
    ├── FAILURE_MODES.md
    └── adr/
```

---

## 6. Phase 1 — Core C++ infrastructure

**Objective:** Build reusable components that form the foundation of the gateway.

### 6.1 RAII-based file descriptor management

In Linux, sockets, files and `epoll` instances are represented using file descriptors. If these descriptors are not closed properly, the application can eventually exhaust its available resources.

Create a move-only resource wrapper:

```cpp
#pragma once

#include <unistd.h>
#include <utility>

namespace flux {

class FileDescriptor {
private:
    int fd = -1;

public:
    explicit FileDescriptor(int fd = -1) noexcept
        : fd(fd) {}

    ~FileDescriptor() {
        reset();
    }

    FileDescriptor(const FileDescriptor&) = delete;

    FileDescriptor& operator=(
        const FileDescriptor&
    ) = delete;

    FileDescriptor(FileDescriptor&& other) noexcept
        : fd(std::exchange(other.fd, -1)) {}

    FileDescriptor& operator=(
        FileDescriptor&& other
    ) noexcept {
        if (this != &other) {
            reset();
            fd = std::exchange(other.fd, -1);
        }

        return *this;
    }

    int get() const noexcept {
        return fd;
    }

    bool valid() const noexcept {
        return fd >= 0;
    }

    int release() noexcept {
        return std::exchange(fd, -1);
    }

    void reset() noexcept {
        if (fd >= 0) {
            close(fd);
            fd = -1;
        }
    }
};

}
```

**Concepts demonstrated:** RAII, move semantics, ownership, exception safety and resource management.

Use this wrapper in the socket, connection and `epoll` components.

### 6.2 Thread pool

Creating a new thread for every incoming request is expensive and can exhaust system resources. Instead, create a fixed number of reusable worker threads.

**Required thread pool functionalities:**

- Fixed number of worker threads.
- Bounded task queue.
- Thread-safe task submission.
- Condition-variable-based worker notification.
- Support for futures and packaged tasks.
- Graceful shutdown.
- Rejection policy when the queue is full.
- Queue utilization metrics.
- Exception handling inside worker threads.

**Learn these C++ facilities during implementation:**

- `std::thread`
- `std::jthread`
- `std::mutex`
- `std::shared_mutex`
- `std::unique_lock`
- `std::lock_guard`
- `std::condition_variable`
- `std::atomic`
- `std::future`
- `std::promise`
- `std::packaged_task`
- `std::stop_token`

Start with a mutex-protected queue. Implement a lock-free queue later and benchmark whether it actually improves performance.

### 6.3 Memory management

Network applications allocate buffers frequently. Excessive allocation can cause memory fragmentation, allocator contention and unpredictable latency.

Implement the following incrementally:

| Component | Purpose |
| :--- | :--- |
| Byte buffer | Store incoming and outgoing bytes |
| Ring buffer | Reduce data movement |
| Object pool | Reuse frequently allocated objects |
| Fixed-size memory pool | Efficient allocation of common buffers |
| Arena allocator | Allocate request-scoped objects together |
| Per-thread allocator | Reduce cross-thread contention |

A sample request buffer interface:

```cpp
class Buffer {
public:
    void append(const char* data, size_t size);

    std::span<const char> readable() const;

    void consume(size_t size);

    void reserve(size_t size);

    size_t readableBytes() const;

    size_t writableBytes() const;

    void clear();
};
```

> Be careful with `std::span` and `std::string_view`. They do not own the underlying memory, so they must not outlive the corresponding buffer.

### 6.4 Timer management

Timers are required for connection expiration, request deadlines, retries, health checks and cache eviction.

Start with a min-heap:

```cpp
struct Timer {
    uint64_t id;

    std::chrono::steady_clock::time_point expiry;

    std::function<void()> callback;
};
```

Compare timer implementations as the project progresses:

| Approach | Insertion | Get next expiry |
| :--- | :--- | :--- |
| Unsorted collection | $O(1)$ | $O(n)$ |
| Min-heap | $O(\log n)$ | $O(1)$ |
| Balanced BST | $O(\log n)$ | $O(1)^*$ |
| Timing wheel | Typically $O(1)$ | Depends on design |

*\*When the minimum element is maintained.*

Use `std::chrono::steady_clock` for elapsed-time measurements because wall-clock changes should not affect request deadlines.

> **Phase completion criteria:** A tested core library containing resource wrappers, a bounded thread pool, reusable buffers and timer management.

---

## 7. Phase 2 — Networking engine

This is the most important phase for understanding C++ systems programming.

### 7.1 Build a basic TCP server

Study these Linux socket APIs:

| System call | Responsibility |
| :--- | :--- |
| `socket()` | Create socket |
| `bind()` | Associate socket with address |
| `listen()` | Start listening |
| `accept()` / `accept4()` | Accept client connection |
| `connect()` | Establish upstream connection |
| `recv()` | Receive bytes |
| `send()` | Send bytes |
| `setsockopt()` | Configure socket |
| `fcntl()` | Configure descriptor flags |
| `shutdown()` | Shut down communication direction |
| `close()` | Release socket |

Start with a blocking TCP echo server:

```cpp
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <iostream>

int main() {
    int serverFd = socket(AF_INET, SOCK_STREAM, 0);

    if (serverFd < 0) {
        return 1;
    }

    sockaddr_in address{};

    address.sin_family = AF_INET;
    address.sin_port = htons(8080);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(
        serverFd,
        reinterpret_cast<sockaddr*>(&address),
        sizeof(address)
    ) < 0) {
        close(serverFd);
        return 1;
    }

    if (listen(serverFd, 128) < 0) {
        close(serverFd);
        return 1;
    }

    std::cout << "Listening on port 8080\n";

    while (true) {
        int clientFd = accept(
            serverFd,
            nullptr,
            nullptr
        );

        if (clientFd < 0) {
            if (errno == EINTR) continue;
            break;
        }

        char buffer[4096];

        ssize_t n;

        while ((n = recv(
            clientFd,
            buffer,
            sizeof(buffer),
            0
        )) > 0) {

            ssize_t sent = 0;

            while (sent < n) {
                ssize_t s = send(
                    clientFd,
                    buffer + sent,
                    n - sent,
                    MSG_NOSIGNAL
                );

                if (s < 0 && errno == EINTR) {
                    continue;
                }

                if (s <= 0) break;

                sent += s;
            }

            if (sent != n) break;
        }

        close(clientFd);
    }

    close(serverFd);
}
```

This is a learning implementation, not the final architecture. It handles clients sequentially and does not yet support deadlines or graceful shutdown.

### 7.2 Evolve the concurrency architecture

Implement four versions of the server and benchmark them:

1. **Version 1: Sequential server** — One client is processed at a time. A slow client can block every other client.
2. **Version 2: Thread per connection** — Multiple clients run concurrently, but thread memory and context switching become expensive under high concurrency.
3. **Version 3: Thread pool** — Limits thread creation, but blocking sockets can still occupy workers for long periods.
4. **Version 4: Event-driven server** — A small number of threads manage many nonblocking connections using readiness notifications.

Version 4 should become the foundation of FluxGateway.

### 7.3 Implement epoll

Linux `epoll` allows a thread to monitor many file descriptors for I/O readiness.

Learn the following:

- Functions: `epoll_create1()`, `epoll_ctl()`, `epoll_wait()`
- Events: `EPOLLIN`, `EPOLLOUT`, `EPOLLERR`, `EPOLLHUP`, `EPOLLRDHUP`, `EPOLLET`, `EPOLLONESHOT`
- Operations: `EPOLL_CTL_ADD`, `EPOLL_CTL_MOD`, `EPOLL_CTL_DEL`

Start with level-triggered mode. Move to edge-triggered mode after understanding nonblocking reads, partial writes and buffer management.

In edge-triggered mode, sockets generally need to be drained until the operation returns `EAGAIN` to avoid leaving unread data without another notification. *(Source: Linux man page)*

Your event loop will conceptually look like this (pseudocode illustrating the execution model):

```cpp
while (running) {
    int count = epoll_wait(
        epollFd,
        events,
        maxEvents,
        timeout
    );

    if (count < 0) {
        if (errno == EINTR) continue;
        break;
    }

    for (int i = 0; i < count; i++) {
        dispatch(events[i]);
    }

    processExpiredTimers();
    processPendingTasks();
}
```

### 7.4 Multi-reactor architecture

A single event loop cannot fully utilize a multi-core processor. Implement a multi-reactor architecture.

Each reactor should own its assigned connections. This avoids unnecessary locks on connection state.

Use `eventfd` to notify an event loop when another thread submits work. Later, compare a dedicated acceptor with an architecture using `SO_REUSEPORT`, where multiple reactors can accept connections independently.

Given your i9-13900HX laptop, you can benchmark configurations with 1, 2, 4, 8 and 16 event-loop threads rather than assuming the maximum thread count will produce the best performance.

### 7.5 Networking challenges to handle

| Problem | Solution |
| :--- | :--- |
| Partial reads | Accumulate bytes in input buffer |
| Partial writes | Maintain output buffer |
| Slow clients | Timeouts and bounded buffers |
| Client disconnection | Clean up connection ownership |
| Excessive connections | Admission control |
| Blocked upstream | Nonblocking upstream I/O |
| Event-loop starvation | Limit work per iteration |
| Cross-thread communication | Thread-safe queue + `eventfd` |
| File descriptor reuse | Safe connection IDs or generation counters |
| Excessive memory usage | Backpressure and connection limits |

> **Phase completion criteria:** A multi-reactor TCP server capable of handling concurrent echo clients without resource leaks or unbounded memory growth.

---

## 8. Phase 3 — HTTP protocol engine

TCP transmits a stream of bytes. It does not understand HTTP requests or message boundaries. Your HTTP layer must convert incoming bytes into structured requests.

### 8.1 HTTP message representation

```http
GET /api/users?id=100 HTTP/1.1
Host: localhost:8080
Authorization: Bearer token
Accept: application/json
Connection: keep-alive
```

Create request and response models:

```cpp
struct HttpHeader {
    std::string name;
    std::string value;
};

struct HttpRequest {
    std::string method;
    std::string target;
    std::string version;

    std::vector<HttpHeader> headers;

    std::vector<char> body;
};

struct HttpResponse {
    int statusCode;

    std::vector<HttpHeader> headers;

    std::vector<char> body;
};
```

Use a collection that preserves repeated header fields instead of assuming every header has a unique name.

The above models are suitable for the initial implementation. Introduce streaming bodies later to avoid loading large requests entirely into memory.

### 8.2 HTTP parsing state machine

Invalid input can transition from any parsing state to an error state.

```cpp
enum class ParserState {
    RequestLine,
    Headers,
    FixedLengthBody,
    ChunkSize,
    ChunkData,
    ChunkTerminator,
    Trailers,
    Complete,
    Error
};
```

Your parser must support incremental input because a request may arrive across multiple TCP reads. Multiple requests may also be present in a single input buffer.

### 8.3 Protocol correctness

| Feature | Implementation priority |
| :--- | :--- |
| `GET`, `POST`, `PUT`, `DELETE`, `PATCH`, `HEAD` | Initial |
| Request and response headers | Initial |
| `Content-Length` framing | Initial |
| HTTP persistent connections | High |
| Chunked transfer encoding | High |
| Streaming request/response bodies | High |
| Informational responses | High |
| HTTP pipelining | Later |
| WebSocket upgrades | Advanced |
| HTTP/2 | Advanced |

HTTP parsing has significant security implications. Ambiguous message framing can create request-smuggling vulnerabilities when the gateway and backend interpret a message differently. Follow RFC 9112 and reject malformed or ambiguous requests under a strict parsing policy. *(Source: RFC Editor)*

Configure hard limits for request lines, header count, header size and body size.

> **Phase completion criteria:** Your server can communicate reliably with `curl`, correctly parse fragmented requests and handle malformed input without crashing.
>
> **Primary reference:** RFC 9112 — HTTP/1.1.

---

## 9. Phase 4 — Reverse proxy and routing engine

A reverse proxy accepts client requests and forwards them to an appropriate backend service.

### 9.1 Basic routing

Client request:

```http
GET /api/users/123
```

Gateway routing table:

```text
/api/users/*      → User Service
/api/orders/*     → Order Service
/api/payments/*   → Payment Service
/api/products/*   → Product Service
```

### 9.2 Routing algorithms

Start with simple prefix matching and gradually implement more advanced algorithms:

| Routing approach | Use case |
| :--- | :--- |
| Hash map | Exact route matching |
| Linear scan | Simple prefix matching |
| Trie | Hierarchical URL prefixes |
| Radix tree | Compressed prefix matching |
| Host-based routing | Multiple domains |
| Header-based routing | API versions and canary releases |
| Method-based routing | Different policies for `GET` and `POST` |
| Regex routing | Complex patterns with execution limits |

For example: Trie-based URL routing using path segments.

### 9.3 Low-level design

```cpp
struct Route {
    std::string path;
    std::string method;
    std::string upstreamName;

    bool requiresAuth;
    bool cachingEnabled;
};

class Router {
public:
    void addRoute(Route route);

    void removeRoute(const std::string& path);

    std::optional<Route> match(
        const HttpRequest& request
    ) const;
};
```

Define deterministic route precedence, for example:

```text
Exact match
    ↓
Longest prefix match
    ↓
Parameterized route
    ↓
Regex route
    ↓
Default route
    ↓
404 Not Found
```

### 9.4 Header forwarding

A proxy must correctly handle connection-specific headers and forwarding metadata. Support:

```http
X-Request-ID: generated-request-id
X-Forwarded-For: client-address
X-Forwarded-Proto: https
Via: 1.1 FluxGateway
```

Do not blindly trust `X-Forwarded-For` received from external clients. Define trusted proxy boundaries and sanitize forwarding headers accordingly.

Remove connection-specific headers appropriately and ensure the outbound message framing matches the actual body being forwarded.

> **Phase completion criteria:** Route traffic from a single public endpoint to multiple backend services and correctly forward HTTP responses.

---

## 10. Phase 5 — Load balancing

Create an extensible load balancing module using the Strategy design pattern.

### 10.1 Algorithms to implement

*Interactive load balancing simulator: Round robin / Weighted RR (12 incoming requests — illustrative distribution assuming all backends are healthy and no concurrent scheduling effects).*

| Algorithm | Best application | Complexity* |
| :--- | :--- | :--- |
| Round robin | Identical backend capacity | $O(1)$ |
| Smooth weighted round robin | Different server capacities | $O(n)$ |
| Random | Simple stateless distribution | $O(1)$ |
| Least connections | Uneven request durations | $O(n)$ |
| Power of two choices | Large backend clusters | $O(1)$ |
| IP hash | Basic session affinity | $O(1)$ |
| Consistent hashing | Stable routing during membership changes | $O(\log n)$ |
| EWMA latency | Latency-aware routing | Implementation dependent |

*\*Typical selection complexity for straightforward implementations with a prepared healthy-backend collection.*

### 10.2 Strategy pattern

```cpp
struct Backend {
    std::string id;
    std::string host;

    uint16_t port;
    int weight = 1;

    std::atomic<bool> healthy{true};

    std::atomic<int> activeRequests{0};
};

using BackendPtr = std::shared_ptr<Backend>;

class LoadBalancer {
public:
    virtual BackendPtr select(
        std::span<const BackendPtr> backends
    ) = 0;

    virtual ~LoadBalancer() = default;
};
```

Round-robin implementation:

```cpp
class RoundRobin : public LoadBalancer {
private:
    std::atomic<size_t> index{0};

public:
    BackendPtr select(
        std::span<const BackendPtr> backends
    ) override {
        size_t n = backends.size();

        if (n == 0) return nullptr;

        size_t start = index.fetch_add(
            1,
            std::memory_order_relaxed
        );

        for (size_t i = 0; i < n; i++) {
            auto& backend = backends[
                (start + i) % n
            ];

            if (backend->healthy.load()) {
                return backend;
            }
        }

        return nullptr;
    }
};
```

This implementation has a worst-case selection complexity of $O(n)$ because it checks backend health dynamically. Maintain a prepared healthy-backend snapshot if you want constant-time round-robin selection.

### 10.3 Consistent hashing

Study consistent hashing using virtual nodes (e.g., Server A, Server B, Server C).

Requests are hashed onto the ring and assigned to the next available virtual node clockwise.

Consistent hashing helps reduce the number of remapped keys when backends are added or removed. Use cases include session affinity and routing requests to cache-owning backend instances.

> **Phase completion criteria:** Support at least four configurable algorithms with automated distribution and concurrent-access tests.

---

## 11. Phase 6 — Upstream connection pooling

Without connection pooling, the gateway creates a new TCP connection for each backend request. This introduces connection setup overhead and, for HTTPS, potentially additional TLS handshake overhead.

Required capabilities include maximum connections per backend, idle connection reuse, asynchronous acquisition, bounded waiting queues, idle timeouts, connection validation and graceful cleanup.

```cpp
class ConnectionPool {
public:
    void asyncAcquire(
        const BackendPtr& backend,
        AcquireCallback callback
    );

    void release(
        std::unique_ptr<Connection> connection
    );

    void discard(
        std::unique_ptr<Connection> connection
    );

    void evictExpiredConnections();
};
```

For HTTP/1.1, begin with one active request per upstream connection. Return the connection to the pool only after the response has been completely consumed and the protocol permits reuse.

For the multi-reactor architecture, maintain per-reactor pools to minimize synchronization. The trade-off is that connections may be less efficiently shared between workers.

> **Phase completion criteria:** Demonstrate improved request latency and reduced connection creation compared with opening a new connection for every request.

---

## 12. Phase 7 — Rate limiting and backpressure

Rate limiting prevents individual clients from overwhelming the gateway or downstream services.

### 12.1 Algorithms

| Algorithm | Memory usage | Behaviour |
| :--- | :--- | :--- |
| Fixed window | Low | Allows boundary bursts |
| Sliding window log | High | Accurate rolling request count |
| Sliding window counter | Low | Approximate rolling count |
| Token bucket | Low | Supports controlled bursts |
| Leaky bucket | Low | Smooths request processing rate |

### 12.2 Token bucket algorithm

Each client receives a bucket with a maximum token capacity. Requests consume tokens, and tokens are replenished at a configured rate.

$$T = \min(C, T_{\text{old}} + r\Delta t)$$

Where:

- $T$ = currently available tokens.
- $C$ = maximum bucket capacity.
- $r$ = token replenishment rate.
- $\Delta t$ = elapsed time.

*(Token bucket simulator reference: e.g., Bucket capacity 10 tokens, Refill rate 3 tokens/sec — requests without available tokens receive HTTP 429.)*

**C++ implementation:**

```cpp
class TokenBucket {
private:
    double capacity;
    double tokens;
    double refillRate;

    std::mutex mutex;

    std::chrono::steady_clock::time_point lastRefill;

public:
    TokenBucket(double capacity, double refillRate)
        : capacity(capacity),
          tokens(capacity),
          refillRate(refillRate),
          lastRefill(std::chrono::steady_clock::now()) {

        if (capacity < 1 || refillRate <= 0) {
            throw std::invalid_argument(
                "Invalid token bucket configuration"
            );
        }
    }

    bool allow() {
        std::lock_guard lock(mutex);

        auto now = std::chrono::steady_clock::now();

        double elapsed =
            std::chrono::duration<double>(
                now - lastRefill
            ).count();

        tokens = std::min(
            capacity,
            tokens + elapsed * refillRate
        );

        lastRefill = now;

        if (tokens < 1.0) {
            return false;
        }

        tokens -= 1.0;

        return true;
    }
};
```

### 12.3 Rate limiting dimensions

Support multiple policies simultaneously:

```yaml
rateLimits:
  global:
    requestsPerSecond: 10000

  perIp:
    requestsPerSecond: 100
    burst: 200

  perUser:
    requestsPerMinute: 1000

  perRoute:
    login:
      requestsPerMinute: 10

    search:
      requestsPerMinute: 200
```

Implement idle-bucket eviction so that requests from large numbers of distinct client identities cannot cause unlimited memory growth.

For distributed rate limiting, compare local per-instance quotas with a Redis-backed shared counter or token bucket. Understand the latency and consistency trade-offs.

### 12.4 Backpressure

Rate limiting controls admission. Backpressure controls how much work the system can hold while processing it.

When the upstream service becomes slower than incoming traffic, queues begin to grow. Use high- and low-watermark thresholds to pause and resume socket reading. Bound upstream pending requests, worker queues and output buffers.

At overload, return an appropriate `503 Service Unavailable`, or `429 Too Many Requests` when rejecting a client due to its quota.

> **Phase completion criteria:** Memory consumption remains bounded during sustained traffic exceeding backend capacity.

---

## 13. Phase 8 — Response caching

Build an in-memory response cache supporting LRU eviction and TTL-based expiration.

### 13.1 Cache architecture

*(Design the cache layer between request routing/middleware and upstream forwarding.)*

### 13.2 LRU data structure

Since you already know DSA, implement the standard $O(1)$ LRU using an unordered map and a doubly linked list.

Add features beyond a standard interview LRU implementation:

| Feature | Purpose |
| :--- | :--- |
| TTL | Expiration |
| Byte-based capacity | Bound total memory usage |
| Maximum object size | Avoid oversized cached responses |
| Cache sharding | Reduce mutex contention |
| Request coalescing | Prevent cache stampede |
| Conditional requests | Support `ETag` revalidation |
| Negative caching | Optionally cache selected failures briefly |
| Cache invalidation | Remove stale entries |

### 13.3 HTTP-specific cache policies

A response cache is more complex than a generic key-value cache.

The cache key may contain the host, normalized request target, request method and relevant `Vary` header dimensions.

Initially, cache only explicitly eligible public `GET` responses. Avoid caching authenticated or personalized responses until you implement correct isolation and HTTP caching semantics.

Study:

```http
Cache-Control: public, max-age=60
Cache-Control: no-store
Cache-Control: private
ETag: "resource-version"
If-None-Match: "resource-version"
Vary: Accept-Encoding
```

For a complete implementation, consult **RFC 9111 — HTTP Caching**.

---

## 14. Phase 9 — Fault tolerance and resilience

This phase will demonstrate many of the system design concepts commonly discussed in software engineering interviews.

### 14.1 Circuit breaker

Consider a payment service that has become unavailable. Continuously forwarding requests consumes connections and creates additional load without producing useful responses.

A circuit breaker temporarily prevents requests from reaching a failing service.

*(Interactive circuit breaker states: Closed, Open, Half-Open — e.g., opening after 3 consecutive failures and transitioning after cooldown.)*

A more advanced implementation should use a rolling statistics window, a minimum request volume and limited half-open probe requests.

### 14.2 Health checking

Implement both active and passive health monitoring:

| Active checks | Passive checks |
| :--- | :--- |
| Periodic HTTP requests | Observe actual traffic |
| TCP connection checks | Detect connection failures |
| Dedicated health endpoints | Measure error rates |
| Independent of client traffic | Detect increased latency |

Use configurable consecutive-failure and consecutive-success thresholds to prevent unstable backends from repeatedly entering and leaving the routing pool.

### 14.3 Retry policy

Retries can improve reliability but can also amplify backend failures.

A common exponential backoff strategy is:

$$d_n = \min(d_{\max}, d_0 \times 2^n)$$

Add randomized jitter to reduce synchronized retry bursts.

| Attempt | Example base delay |
| :--- | :--- |
| First retry | 100 ms |
| Second retry | 200 ms |
| Third retry | 400 ms |
| Fourth retry | 800 ms |

Automatically retry only when the request can be safely replayed, the overall deadline permits it and the retry budget is not exhausted.

Do not blindly retry `POST` requests such as financial transactions. An idempotency key is useful only when the backend implements corresponding idempotency guarantees.

Envoy's circuit-breaking documentation is a useful reference for limiting upstream resource consumption and controlling retries. *(Source: envoy 1.25.3-e99d61 documentation)*

### 14.4 Timeouts

```yaml
timeouts:
  connectMs: 1000
  requestHeaderMs: 5000
  upstreamResponseMs: 5000
  idleConnectionMs: 60000
  totalRequestMs: 10000
```

> These are example values for local testing, not universally suitable production defaults.

Use an absolute request deadline and propagate the remaining time across upstream attempts.

### 14.5 Bulkhead pattern

Create separate resource budgets for backend clusters. A failed payment service cannot consume all connections reserved for other backend services.

> **Phase completion criteria:** Kill, delay or overload a backend and demonstrate that healthy services continue receiving traffic.

---

## 15. Phase 10 — Middleware and security

### 15.1 Middleware pipeline

Use the Chain of Responsibility design pattern to implement middleware:

```cpp
class Middleware {
public:
    virtual Task<HttpResponse> handle(
        RequestContext& context,
        NextHandler next
    ) = 0;

    virtual ~Middleware() = default;
};
```

Here, `Task` and `NextHandler` are proposed asynchronous abstractions that you will define as part of the gateway.

The middleware chain can be constructed dynamically based on route configuration:

```text
Request
   │
   ▼
Request ID Middleware
   │
   ▼
Access Logging Middleware
   │
   ▼
Authentication Middleware
   │
   ▼
Authorization Middleware
   │
   ▼
Rate Limiting Middleware
   │
   ▼
Caching Middleware
   │
   ▼
Upstream Proxy Handler
```

### 15.2 Authentication and authorization

Implement API key authentication and JWT verification using established libraries.

Your JWT verification must validate the signature, allowed algorithm, issuer, audience, expiration and relevant time constraints.

Support route-level authorization policies:

```yaml
authorization:
  routes:
    - path: /api/admin/*
      allowedRoles:
        - admin

    - path: /api/orders/*
      allowedRoles:
        - user
        - admin

    - path: /api/public/*
      authenticationRequired: false
```

Do not build a complete identity provider. Keep token issuance separate from gateway verification.

### 15.3 TLS termination

Use OpenSSL for:

- TLS 1.2 and TLS 1.3.
- Server certificate loading.
- Nonblocking handshake.
- Certificate verification for upstream HTTPS.
- SNI-based certificate selection.
- Certificate rotation.
- Optional mutual TLS.

TLS termination decrypts incoming traffic at the gateway. Use upstream TLS when backend network traffic also requires confidentiality and authentication.

### 15.4 Security threat model

| Threat | Mitigation |
| :--- | :--- |
| Malformed HTTP | Strict parser and fuzz testing |
| Request smuggling | Unambiguous HTTP framing |
| Slowloris | Header deadlines and connection limits |
| Oversized payloads | Body and buffer limits |
| Unauthorized access | Authentication and RBAC |
| Token forgery | Signature and claim verification |
| SSRF | Configured upstream allowlists |
| Open proxy abuse | Prevent arbitrary external destinations |
| Header injection | Header validation |
| IP spoofing through headers | Trusted proxy configuration |
| Cache poisoning | Correct cache key and cache policies |
| Sensitive data exposure | Log redaction |
| Resource exhaustion | Quotas and backpressure |
| Configuration tampering | Authenticated admin control plane |

> **Phase completion criteria:** Security integration tests, parser fuzzing, TLS-enabled communication and route-level access policies.

---

## 16. Phase 11 — Configuration and service discovery

### 16.1 Gateway configuration specification

Your final system should be configurable without changing C++ source code.

```yaml
gateway:
  name: FluxGateway
  listen:
    host: 0.0.0.0
    port: 8080

  workers: 8
  maxConnections: 10000
  maxHeaderBytes: 16384
  maxBodyBytes: 10485760

upstreams:
  user-service:
    loadBalancer: roundRobin

    endpoints:
      - id: users-1
        host: user1
        port: 3000
        weight: 1

      - id: users-2
        host: user2
        port: 3000
        weight: 2

    connectionPool:
      maxConnections: 100
      maxPendingRequests: 200
      idleTimeoutMs: 30000

    healthCheck:
      path: /health
      intervalMs: 5000
      timeoutMs: 1000
      failureThreshold: 3
      successThreshold: 2

    circuitBreaker:
      failureThreshold: 5
      cooldownMs: 10000
      halfOpenMaxRequests: 2

routes:
  - id: users-route
    path: /api/users
    matchType: prefix
    upstream: user-service

    authentication:
      enabled: true
      type: jwt

    rateLimit:
      algorithm: tokenBucket
      requestsPerSecond: 100
      burst: 200

    cache:
      enabled: false

    retry:
      maxRetries: 2
      backoffMs: 100
      safeMethodsOnly: true

telemetry:
  logLevel: info
  metricsPort: 9090
  accessLogs: true

admin:
  host: 127.0.0.1
  port: 8081
```

> These configuration values are starting points for development and must be tuned using load tests.

### 16.2 Hot configuration reload

A production-oriented gateway should update routes without interrupting existing requests. Use immutable configuration snapshots and atomic pointer replacement.

```cpp
class ConfigManager {
private:
    std::atomic<
        std::shared_ptr<const GatewayConfig>
    > currentConfig;

public:
    std::shared_ptr<const GatewayConfig> get() const {
        return currentConfig.load();
    }

    bool update(GatewayConfig newConfig) {
        if (!validate(newConfig)) {
            return false;
        }

        auto snapshot =
            std::make_shared<const GatewayConfig>(
                std::move(newConfig)
            );

        currentConfig.store(snapshot);

        return true;
    }
};
```

Each request acquires its own configuration snapshot. Existing requests continue using the previous version while new requests use the updated version.

Removed upstreams need a draining lifecycle rather than immediate destruction. Keep mutable runtime counters and connection pools separate from immutable configuration.

### 16.3 Service discovery

Support these mechanisms incrementally:

| Discovery type | Implementation |
| :--- | :--- |
| Static | YAML-defined backend endpoints |
| DNS | Periodic DNS resolution |
| Dynamic | Backend registration API |
| Heartbeat-based | Services renew registration leases |
| External registry | Consul or etcd |
| Kubernetes | Endpoint discovery |

You can implement a simple service registry yourself and later integrate a mature distributed registry.

---

## 17. Phase 12 — Distributed gateway architecture

Once the standalone gateway is working correctly, scale it horizontally.

### 17.1 Control plane responsibilities

Implement a separate C++ service responsible for receiving, validating, versioning and distributing configuration. Define a gRPC interface:

```protobuf
syntax = "proto3";

package flux.control;

service ControlPlane {
    rpc RegisterGateway(RegisterRequest)
        returns (RegisterResponse);

    rpc WatchConfig(ConfigRequest)
        returns (stream ConfigSnapshot);

    rpc ReportConfigStatus(ConfigStatus)
        returns (StatusResponse);

    rpc Heartbeat(HeartbeatRequest)
        returns (HeartbeatResponse);
}
```

The corresponding message definitions should contain gateway identity, configuration version, configuration content or references, validation status and heartbeat information.

### 17.2 Configuration consistency

Proposed configuration update workflow:

```text
Administrator submits configuration
              ↓
Control plane validates configuration
              ↓
Persist new configuration version
              ↓
Stream version to gateway instances
              ↓
Each gateway validates locally
              ↓
Atomically activate new configuration
              ↓
Gateway sends ACK or NACK
              ↓
Control plane records rollout status
```

Configuration convergence across gateway instances will generally be eventually consistent. Do not claim that every instance activates an update simultaneously.

### 17.3 Distributed design decisions

| Problem | Proposed approach |
| :--- | :--- |
| Control plane failure | Continue using last-known-good config |
| Gateway instance failure | External load balancer removes instance |
| Configuration corruption | Validate before activation |
| Configuration rollback | Republish previous valid version |
| Global rate limiting | Redis or centralized quota service |
| Configuration persistence | etcd or durable database |
| Service registry consistency | Strongly consistent registry where required |
| Cache consistency | Per-instance TTL initially |
| Rolling deployment | Readiness and graceful connection draining |
| Network partition | Explicit fail-open or fail-closed policy |

You do not need to implement Raft from scratch for the main project. Use `etcd` for replicated configuration storage and concentrate on gateway-specific distributed coordination. A custom consensus implementation can be a separate advanced extension.

---

## 18. Phase 13 — Observability and administration

### 18.1 Prometheus metrics

Expose a `/metrics` endpoint with metrics such as:

```text
flux_http_requests_total
flux_http_request_duration_seconds
flux_http_active_requests
flux_active_connections
flux_connections_accepted_total

flux_upstream_requests_total
flux_upstream_errors_total
flux_upstream_duration_seconds
flux_upstream_pool_connections

flux_cache_hits_total
flux_cache_misses_total
flux_cache_size_bytes

flux_rate_limit_rejected_total
flux_circuit_breaker_state
flux_pending_requests

flux_config_version
flux_event_loop_lag_seconds
```

Use bounded labels such as configured route names, backend cluster names and HTTP status codes. Avoid labels containing arbitrary URLs, user IDs or request IDs, which can create excessive metric cardinality.

### 18.2 Structured logging

```json
{
  "timestamp": "2026-12-08T10:00:00Z",
  "level": "INFO",
  "requestId": "req-8c12",
  "method": "GET",
  "route": "users-route",
  "statusCode": 200,
  "latencyMs": 4.2,
  "upstream": "user-service",
  "backend": "users-2",
  "cacheStatus": "MISS",
  "retryCount": 0
}
```

### 18.3 Administration API

Keep the administration interface private and protected separately from public traffic.

| Method | Endpoint | Purpose |
| :--- | :--- | :--- |
| `GET` | `/health/live` | Process liveness |
| `GET` | `/health/ready` | Readiness to serve traffic |
| `GET` | `/admin/config` | Current redacted configuration |
| `POST` | `/admin/config/reload` | Validate and reload config |
| `GET` | `/admin/routes` | List routes |
| `GET` | `/admin/upstreams` | Backend health and state |
| `GET` | `/admin/connections` | Connection pool statistics |
| `GET` | `/admin/cache/stats` | Cache information |
| `DELETE` | `/admin/cache` | Authorized cache invalidation |
| `POST` | `/admin/drain` | Graceful shutdown preparation |

### 18.4 Optional management dashboard

You can use Angular or React to create an administrative interface. However, the C++ gateway should remain the focus of the project.

Illustrative dashboard layout (FluxGateway Console — simulated metrics):

- **Status:** Healthy
- **Requests/sec:** 12,480
- **P99 Latency:** 8.4 ms
- **Active Connections:** 2,408
- **Cache Hit Rate:** 86.2%
- **Upstream status:** User Service (Healthy), Order Service (Healthy), Payment Service (Circuit open), Product Service (Healthy)

Build a CLI called `fluxctl` before investing time in the frontend:

```bash
fluxctl status
fluxctl routes list
fluxctl upstreams list
fluxctl config validate gateway.yaml
fluxctl config reload gateway.yaml
fluxctl metrics
fluxctl cache clear
fluxctl gateway drain
```

A working administration CLI itself demonstrates tooling and systems engineering skills.

---

## 19. Complete low-level design

### 19.1 Major classes and responsibilities

| Class | Responsibility |
| :--- | :--- |
| `Application` | Application initialization and shutdown |
| `FileDescriptor` | RAII descriptor ownership |
| `Socket` | Socket operations |
| `TcpServer` | Accept incoming connections |
| `EventLoop` | Dispatch I/O events and timers |
| `EpollPoller` | `epoll` abstraction |
| `Connection` | Connection lifecycle |
| `Buffer` | Network buffer management |
| `ThreadPool` | Background task execution |
| `TimerQueue` | Timer scheduling |
| `HttpParser` | Incremental HTTP parsing |
| `HttpRequest` | Request representation |
| `HttpResponse` | Response representation |
| `Router` | Route selection |
| `RouteTrie` | Prefix-based routing |
| `MiddlewareChain` | Execute request-processing policies |
| `UpstreamCluster` | Manage backend group |
| `Backend` | Individual backend state |
| `LoadBalancer` | Backend selection interface |
| `ConnectionPool` | Reusable upstream connections |
| `HealthChecker` | Backend health monitoring |
| `RateLimiter` | Request admission policies |
| `ResponseCache` | HTTP response caching |
| `CircuitBreaker` | Failure isolation |
| `RetryPolicy` | Controlled retry decisions |
| `ConfigManager` | Configuration snapshots |
| `ServiceRegistry` | Dynamic backend discovery |
| `MetricsRegistry` | Metric aggregation |
| `ControlPlaneClient` | Configuration synchronization |

### 19.2 UML class diagram

Illustrative class relationships. Exact ownership and asynchronous interfaces will be refined during implementation.

### 19.3 Design patterns implemented

| Design pattern | Application |
| :--- | :--- |
| Reactor | Network I/O event processing |
| Strategy | Load balancing and rate limiting |
| Chain of Responsibility | Middleware |
| Factory | Creating algorithms from configuration |
| Observer | Configuration and health change notifications |
| State | HTTP parser and circuit breaker |
| Object Pool | Reusable connections and buffers |
| Producer-Consumer | Worker task queues |
| Builder | Constructing immutable configuration |
| Adapter | Networking and protocol abstractions |
| Facade | Gateway public interface |
| Dependency Injection | Testable service components |
| Bulkhead | Backend resource isolation |
| Circuit Breaker | Failure protection |

Avoid adding design patterns simply to increase the number of patterns used. Every pattern should solve an identifiable design problem.

---

## 20. Capacity planning and system design mathematics

One of the best ways to demonstrate system design knowledge is to calculate expected resource requirements before writing code.

### 20.1 Little's Law

$$L = \lambda W$$

Where $L$ is the average number of requests in the system, $\lambda$ is the request arrival rate, and $W$ is the average time spent in the system.

For example, 10,000 requests per second with an average processing time of 50 ms implies approximately 500 concurrent in-flight requests in a stable system.

### 20.2 Interactive capacity calculator

Example FluxGateway capacity planner inputs and outputs:

| Parameter | Value |
| :--- | :--- |
| Incoming throughput | 10,000 req/s |
| Average response latency | 50 ms |
| Open client connections | 10,000 |
| Buffer allocation per connection | 64 KiB |
| Average response body | 4 KiB |
| Cache hit rate | 40% |
| **Average in-flight requests** | **500** |
| **Client buffer memory** | **625.0 MiB** |
| **Client response bandwidth** | **327.7 Mbps** |
| **Upstream request rate** | **6,000 req/s** |

> Approximate calculations. Memory excludes kernel socket buffers, upstream connections, TLS state, cache storage and application overhead. Bandwidth excludes headers and transport overhead. Upstream rate assumes one request per cache miss without retries.

### 20.3 Important performance equations

| Metric | Formula |
| :--- | :--- |
| Throughput | Completed requests / elapsed time |
| Cache hit ratio | Cache hits / cache lookups |
| Error rate | Failed requests / total requests |
| CPU time per request | Total CPU time / completed requests |
| Speedup | Single-thread execution time / parallel execution time |
| Parallel efficiency | Speedup / number of workers |

Amdahl's Law is also relevant when scaling the gateway across CPU cores:

$$S(p) = \frac{1}{(1-f) + \frac{f}{p}}$$

Where $f$ represents the parallelizable fraction and $p$ is the number of processing elements.

A global lock in the routing, cache or metrics module can significantly limit scaling even when networking itself is parallelized.

---

## 21. Testing strategy

### 21.1 Unit testing

Use GoogleTest for independent component testing:

```text
tests/unit/
├── fileDescriptorTest.cpp
├── bufferTest.cpp
├── threadPoolTest.cpp
├── httpParserTest.cpp
├── routerTest.cpp
├── roundRobinTest.cpp
├── consistentHashTest.cpp
├── tokenBucketTest.cpp
├── lruCacheTest.cpp
├── circuitBreakerTest.cpp
└── configManagerTest.cpp
```

Inject a controllable clock into rate limiters, caches and circuit breakers so that tests do not rely on sleeping for real time intervals.

### 21.2 Integration testing

Run the gateway with several mock backend services:

| Test | Expected outcome |
| :--- | :--- |
| Route `GET` request | Correct backend receives request |
| Forward `POST` body | Payload remains correct |
| Fragmented HTTP message | Parser reconstructs message |
| Invalid HTTP framing | Request rejected |
| Rate limit exceeded | HTTP 429 |
| No healthy backend | HTTP 503 |
| Upstream connection failure | Appropriate gateway error |
| Upstream timeout | HTTP 504 when response has not started |
| Cache hit | No upstream request |
| Configuration reload | New route becomes available |
| TLS verification | Invalid certificate rejected |
| Client disconnect | Upstream work cancelled where possible |

### 21.3 Failure injection testing

This is particularly valuable for demonstrating distributed system design:

| Failure scenario | Expected system behaviour |
| :--- | :--- |
| Backend process terminated | Remove backend from routing |
| Backend response delayed | Enforce request deadline |
| Backend repeatedly returns errors | Circuit breaker opens |
| Gateway process terminated | Remaining gateway instances serve traffic |
| Control plane unavailable | Last valid config remains active |
| Invalid config distributed | Gateway rejects update |
| Redis unavailable | Configured rate-limiter fallback applies |
| Queue capacity exhausted | Reject or pause additional work |
| Client stops consuming response | Bounded output buffering |
| Network partition | Follow documented consistency policy |

Use Linux `tc netem` or Toxiproxy in your local test environment to simulate latency, connection instability and packet loss.

### 21.4 Sanitizers and fuzzing

Create separate development configurations for:

```bash
-fsanitize=address,undefined
```

and:

```bash
-fsanitize=thread
```

AddressSanitizer and ThreadSanitizer should generally be used in separate builds.

For the HTTP parser, implement a fuzz-testing target that accepts arbitrary byte streams and checks that parsing never causes memory corruption, crashes or uncontrolled resource consumption.

> Do not expose the educational parser publicly merely because it passes a small test suite.

---

## 22. Performance benchmarking

Benchmark FluxGateway against a baseline direct backend connection and an established reverse proxy such as Nginx.

### 22.1 Benchmark tools

| Tool | Purpose |
| :--- | :--- |
| `wrk` | HTTP throughput and latency |
| `k6` | Realistic workload simulation |
| ApacheBench | Basic HTTP benchmarking |
| Google Benchmark | Individual C++ components |
| `perf` | CPU profiling |
| FlameGraph | Visualize CPU hotspots |
| `heaptrack` | Allocation profiling |
| Valgrind | Memory debugging |
| `strace` | System call analysis |

Example command:

```bash
wrk -t8 -c1000 -d30s --latency \
    http://localhost:8080/api/users
```

Repeat tests across multiple runs, include a warm-up period and monitor whether the load generator itself becomes the bottleneck.

### 22.2 Suggested engineering targets

| Target | Value | Notes |
| :--- | :--- | :--- |
| Concurrent connections | 10,000+ | Long-lived connection handling |
| HTTP throughput | 10,000+ req/s | Small local HTTP workloads |
| Added P99 latency | < 5 ms | Compared with direct backend |
| Memory stability | Bounded | Sustained overload conditions |
| Configuration reload | 0 downtime | Valid route update scenario |
| Backend failover | < 5 sec | With suitably configured checks |

> These are proposed targets, not measured performance or guaranteed results. Adjust them after testing on your hardware and with realistic payloads.

### 22.3 Benchmark experiments

Perform experiments that isolate individual architectural changes:

| Experiment | Compare |
| :--- | :--- |
| I/O architecture | Blocking vs `epoll` |
| Concurrency | Thread per client vs reactor |
| Multi-core scaling | 1, 2, 4, 8, 16 reactors |
| Connection reuse | Enabled vs disabled |
| Cache performance | Cache hits vs misses |
| Buffer allocation | Standard allocation vs memory pool |
| Load balancing | Round robin vs least connections |
| Synchronization | Global lock vs sharded state |
| TLS overhead | HTTP vs HTTPS |
| Horizontal scaling | 1, 2, 3 gateway instances |
| Failure resilience | Circuit breaker enabled vs disabled |

### 22.4 Expected benchmark documentation format

Maintain a table such as the following in `BENCHMARKS.md`:

| Configuration | RPS | P50 | P99 | CPU | RAM |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Blocking server | TBD | TBD | TBD | TBD | TBD |
| Thread per client | TBD | TBD | TBD | TBD | TBD |
| Thread pool | TBD | TBD | TBD | TBD | TBD |
| Single reactor | TBD | TBD | TBD | TBD | TBD |
| Multi-reactor | TBD | TBD | TBD | TBD | TBD |
| Multi-reactor + pooling | TBD | TBD | TBD | TBD | TBD |
| Multi-reactor + caching | TBD | TBD | TBD | TBD | TBD |
| Nginx baseline | TBD | TBD | TBD | TBD | TBD |

Do not assume your gateway must outperform Nginx to make the project successful. Explaining why a performance gap exists is itself valuable engineering work.

---

## 23. Development environment setup

Use Ubuntu through WSL2 for initial development. For final performance validation, preferably test on a native Linux machine or Linux VM as well, since WSL can introduce networking and virtualization differences.

### 23.1 Install dependencies

```bash
sudo apt update

sudo apt install -y \
    build-essential \
    clang \
    clang-format \
    clang-tidy \
    cmake \
    ninja-build \
    gdb \
    git \
    pkg-config \
    libssl-dev \
    libboost-all-dev \
    libyaml-cpp-dev \
    libspdlog-dev \
    libgtest-dev \
    nlohmann-json3-dev \
    valgrind \
    curl
```

### 23.2 Initial CMake configuration

```cmake
cmake_minimum_required(VERSION 3.20)

project(
    FluxGateway
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Threads REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(spdlog REQUIRED)
find_package(yaml-cpp REQUIRED)

add_library(flux_core STATIC
    src/core/threadPool.cpp
    src/core/timerQueue.cpp
    src/network/socket.cpp
    src/network/eventLoop.cpp
    src/network/epollPoller.cpp
)

target_include_directories(
    flux_core PUBLIC include
)

target_link_libraries(flux_core PUBLIC
    Threads::Threads
    OpenSSL::SSL
    OpenSSL::Crypto
    spdlog::spdlog
    yaml-cpp
)

target_compile_options(flux_core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

add_executable(fluxgateway
    apps/gateway/main.cpp
)

target_link_libraries(
    fluxgateway PRIVATE flux_core
)
```

> This is a proposed initial CMake configuration. Create the referenced source files as you implement the respective modules.

### 23.3 Build commands

Debug build:

```bash
cmake -S . -B build \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug

cmake --build build

./build/fluxgateway
```

Release build:

```bash
cmake -S . -B build-release \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release

cmake --build build-release
```

---

## 24. Complete 16-week development roadmap

Weeks are approximate milestones. Testing should occur throughout the project, not just during the final weeks.

**Implementation checklist (0 of 38 tasks completed):**

### v0.1 — Networking foundation
- [ ] RAII socket wrapper
- [ ] Blocking TCP server
- [ ] Bounded thread pool
- [ ] Nonblocking `epoll` server
- [ ] Multi-reactor architecture

### v0.2 — Working reverse proxy
- [ ] Incremental HTTP parser
- [ ] HTTP response parser
- [ ] Basic upstream forwarding
- [ ] Prefix-based routing
- [ ] Persistent connections

### v0.3 — Traffic management
- [ ] Round robin
- [ ] Weighted round robin
- [ ] Least connections
- [ ] Consistent hashing
- [ ] Upstream connection pools

### v0.4 — Gateway policies
- [ ] Middleware pipeline
- [ ] Token bucket rate limiter
- [ ] Sliding window rate limiter
- [ ] LRU response cache
- [ ] Backpressure

### v0.5 — Reliability and security
- [ ] Health checks
- [ ] Circuit breaker
- [ ] Retries and deadlines
- [ ] JWT verification
- [ ] TLS termination
- [ ] Graceful shutdown

### v0.6 — Distributed gateway
- [ ] Configuration hot reload
- [ ] Service discovery
- [ ] gRPC control plane
- [ ] Multiple gateway instances
- [ ] Distributed rate limiting

### v1.0 — Portfolio release
- [ ] Prometheus and Grafana
- [ ] Administration CLI
- [ ] Unit and integration tests
- [ ] Fuzz and failure tests
- [ ] Performance benchmarks
- [ ] Docker deployment
- [ ] Complete technical documentation

The first major milestone should be **v0.3**: a working, multithreaded C++ reverse proxy with multiple load balancing algorithms and reusable upstream connections. That alone is a substantial systems programming project.

---

## 25. Learning resources

- **Effective Modern C++ — Scott Meyers**: Move semantics, smart pointers, type deduction and resource management. Despite targeting C++11/14, its ownership and modern C++ principles remain valuable.
- **C++ Concurrency in Action (Second Edition) — Anthony Williams**: Threads, mutexes, atomic operations, memory ordering and concurrent data structures.
- **The Linux Programming Interface — Michael Kerrisk**: System calls, Linux sockets, processes, threads, signals and `epoll`.
- **Designing Data-Intensive Applications — Martin Kleppmann**: Distributed systems, replication, consistency, fault tolerance and architectural trade-offs.

### 25.1 Free technical resources

| Resource | Topics |
| :--- | :--- |
| The Cherno C++ Series | Advanced C++ fundamentals |
| LearnCpp | Modern C++ |
| cppreference | Standard library reference |
| Beej's Guide to Network Programming | Socket programming |
| Linux manual pages | System calls and `epoll` |
| RFC 9110 | HTTP semantics |
| RFC 9112 | HTTP/1.1 implementation |
| Boost.Asio | Asynchronous networking |
| Boost.Beast | HTTP and WebSocket primitives |
| OpenSSL documentation | TLS |
| GoogleTest documentation | C++ testing |
| gRPC C++ documentation | Control plane RPC |
| OWASP Cheat Sheets | Security engineering |
| Prometheus documentation | Monitoring |

### 25.2 Open-source projects to study

| Project | What to learn |
| :--- | :--- |
| Nginx | Worker model, event loops, reverse proxy |
| Envoy | C++ gateway architecture, filters, control plane |
| HAProxy | Load balancing and reliability |
| Muduo | C++ Reactor architecture |
| libevent | Event-driven networking |
| libuv | Asynchronous I/O |
| Proxygen | C++ HTTP framework |
| Pistache | Modern C++ HTTP server |

I would specifically study **Muduo** for networking architecture, **Nginx** for performance engineering and **Envoy** for overall gateway system design.

---

## 26. Advanced features after v1.0

Once the core gateway is stable, you can select additional extensions based on your career interests:

| Extension | Concepts demonstrated | Difficulty |
| :--- | :--- | :--- |
| HTTP/2 | Multiplexing, flow control | High |
| HTTP/3 and QUIC | Modern transport protocols | Very high |
| WebSocket proxy | Bidirectional streaming | Medium |
| Canary deployment | Traffic splitting | Medium |
| Blue-green deployment | Release engineering | Medium |
| API versioning | Dynamic routing | Low |
| WebAssembly plugins | Sandboxed extensibility | Very high |
| eBPF observability | Kernel-level monitoring | Very high |
| `io_uring` networking | Advanced Linux asynchronous I/O | High |
| NUMA-aware memory pools | Hardware-aware performance | Very high |
| Lock-free queues | Advanced concurrency | High |
| Adaptive load balancing | Feedback-driven scheduling | High |
| Custom DNS resolver | Networking internals | High |
| Distributed tracing | Cross-service observability | Medium |
| gRPC proxying | HTTP/2 and streaming RPC | High |
| AI inference gateway | Batching and model-aware routing | High |

The AI inference gateway extension could be particularly relevant for NVIDIA roles. It could route inference requests based on model availability, GPU memory, backend queue depth and inference latency.

---

## 27. GitHub portfolio and resume presentation

### 27.1 Repository documentation

Your repository should demonstrate the entire engineering process, including decisions and unsuccessful experiments. Include:

- `README.md`
- `ARCHITECTURE.md`
- `LOW_LEVEL_DESIGN.md`
- `PROTOCOL.md`
- `CONCURRENCY_MODEL.md`
- `CAPACITY_PLANNING.md`
- `SECURITY.md`
- `FAILURE_MODES.md`
- `BENCHMARKS.md`
- `DEPLOYMENT.md`

```text
docs/adr/
├── 001-choose-reactor-model.md
├── 002-per-reactor-connection-pools.md
├── 003-http-parser-selection.md
├── 004-immutable-config-snapshots.md
├── 005-cache-sharding.md
├── 006-retry-and-timeout-policy.md
└── 007-distributed-rate-limiting.md
```

Architectural Decision Records should explain the problem, alternatives considered, chosen solution, reasoning and consequences.

### 27.2 Resume project description

Once the corresponding features are actually implemented, you could use the following format:

**FluxGateway — High-Performance Distributed API Gateway**
*C++20, Linux, POSIX Sockets, epoll, OpenSSL, gRPC, Docker, Prometheus*

- Engineered an event-driven API gateway using a multi-reactor architecture, nonblocking TCP sockets, asynchronous request processing, and reusable upstream connection pools.
- Designed extensible routing and load-balancing strategies, token-bucket rate limiting, LRU response caching, and circuit-breaking mechanisms for resilient backend communication.
- Implemented a distributed configuration control plane using gRPC, supporting versioned configuration updates, service discovery, health monitoring, and graceful gateway lifecycle management.
- Evaluated system performance through throughput, tail-latency, resource-utilization, concurrency, and fault-injection benchmarks.

> Add measured throughput, latency or memory improvements after benchmarking. Do not include unimplemented features or hypothetical performance numbers on your resume.

---

## 28. System design interview questions this project prepares you for

| Interview question | Relevant implementation |
| :--- | :--- |
| How does Nginx handle thousands of connections? | Reactor and `epoll` |
| Why is thread-per-request inefficient? | Concurrency architecture |
| How would you design a rate limiter? | Token bucket and sliding window |
| How do you distribute traffic across servers? | Load balancing |
| How does consistent hashing work? | Virtual node hash ring |
| How do you design an LRU cache? | Response cache |
| How do you prevent cascading failures? | Circuit breaker and bulkheads |
| How do you handle slow consumers? | Backpressure |
| How do you avoid duplicate transactions? | Idempotency-aware retries |
| How do you update configuration without downtime? | Immutable snapshots |
| How do you scale across multiple servers? | Distributed gateway cluster |
| What happens during a network partition? | Control plane failure policies |
| How do you identify performance bottlenecks? | Profiling and benchmarking |
| How do you manage memory safely in C++? | RAII and object pools |
| How do you ensure thread safety? | Ownership, locks and atomics |
| How do you improve P99 latency? | Queues, allocation and contention analysis |

---

## 29. Final project scope

**Skills covered by FluxGateway** (subjective coverage ratings for the proposed full implementation):

| Skill area | Coverage |
| :--- | :--- |
| Advanced C++ | 5/5 |
| Low-level design | 5/5 |
| High-level design | 5/5 |
| Networking | 5/5 |
| Operating systems | 5/5 |
| Concurrency | 5/5 |
| Distributed systems | 4.5/5 |
| Performance engineering | 5/5 |
| Security engineering | 4.5/5 |
| Data structures | 4/5 |
| Cloud & infrastructure | 4/5 |
| Database internals | 2/5 |

---

## 30. Where you should start

Considering your existing knowledge of C++, DSA, backend development, Docker, distributed databases and parallel computing, I would follow this exact implementation order:

1. **STEP 01:** RAII File Descriptor Wrapper
2. **STEP 02:** Blocking TCP Echo Server
3. **STEP 03:** Multithreaded TCP Server
4. **STEP 04:** Bounded Thread Pool
5. **STEP 05:** Nonblocking TCP Server
6. **STEP 06:** Single Reactor using `epoll`
7. **STEP 07:** Multi-Reactor Architecture
8. **STEP 08:** Incremental HTTP Parser
9. **STEP 09:** Basic HTTP Server
10. **STEP 10:** Reverse Proxy
11. **STEP 11:** Routing Engine
12. **STEP 12:** Load Balancing
13. **STEP 13:** Connection Pooling
14. **STEP 14:** Middleware Architecture
15. **STEP 15:** Rate Limiting
16. **STEP 16:** Response Caching
17. **STEP 17:** Health Checking
18. **STEP 18:** Circuit Breaker
19. **STEP 19:** Retry and Timeout Management
20. **STEP 20:** TLS and Authentication
21. **STEP 21:** Configuration Hot Reload
22. **STEP 22:** Service Discovery
23. **STEP 23:** Distributed Control Plane
24. **STEP 24:** Observability
25. **STEP 25:** Performance Optimization
26. **STEP 26:** Testing and Documentation

Do not start with the distributed architecture, frontend or Docker deployment. Start with a single C++ program that accepts a TCP connection and understands the bytes it receives. Gradually evolve it into a complete infrastructure product. At every stage, measure performance and document the limitations that motivate the next architectural improvement.

The proposed design uses Linux-specific networking, C++20, an HTTP/1.1-first approach and established libraries for cryptography. These are deliberate scope decisions to keep the project achievable. The code snippets throughout this guide are implementation starting points, not a compiled or tested complete codebase.

For your portfolio, FluxGateway could fill an important gap between KnowledgeOS, which demonstrates how to build distributed applications using infrastructure, and FluxGateway, which would demonstrate that you understand how to engineer the infrastructure itself.
