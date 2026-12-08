# FluxGateway — Implementation Plan (`plan.md`)

This plan translates [reference.md](file:///k:/Projects/API%20gateway/reference.md) into an actionable, milestone-driven engineering blueprint to build **FluxGateway** (a high-performance, multi-reactor, distributed API gateway in C++20) cleanly from first principles.

---

## Core Engineering Principles

1. **Bottom-Up Evolution:** Start with a single-file blocking TCP server, then evolve to nonblocking `epoll`, multi-reactor, HTTP/1.1, reverse proxy, policies, resilience, and finally the distributed control plane. Never start with Docker, the frontend, or gRPC.
2. **Measure Before Optimizing:** Benchmark every concurrency and memory optimization (e.g., mutex queue vs. lock-free queue, standard allocator vs. pool, 1 vs. 2/4/8/16 reactors) and record results in `docs/BENCHMARKS.md`.
3. **Control Plane Off the Critical Path:** The data plane must continue serving traffic using its last-known-good immutable configuration snapshot even if the control plane is unreachable.
4. **Deterministic Testing:** Inject a controllable clock into timers, rate limiters, caches, and circuit breakers so unit tests never rely on real-time `sleep()`.
5. **Security & Correctness First:** Follow RFC 9112 strictly for HTTP parsing (with hard size/count limits and fuzzing), and never implement custom cryptographic primitives (use OpenSSL / `jwt-cpp`).

---

## Milestone 0: Environment & Repository Bootstrap (Week 0)

**Goal:** Set up a reproducible C++20 Linux/WSL2 build, sanitizer presets, directory layout, and CI pipeline.

### Tasks
- [ ] **Environment Setup (WSL2 Ubuntu / Linux):** Install `build-essential`, `clang`, `clang-format`, `clang-tidy`, `cmake`, `ninja-build`, `gdb`, `pkg-config`, `libssl-dev`, `libboost-all-dev`, `libyaml-cpp-dev`, `libspdlog-dev`, `libgtest-dev`, `nlohmann-json3-dev`, `valgrind`, `curl`.
- [x] **Scaffold Directory Structure:**
  - `apps/{gateway,control-plane,fluxctl}/main.cpp`
  - `include/flux/{core,network,http,tls,routing,upstream,loadbalancer,middleware,ratelimit,cache,resilience,discovery,security,config,telemetry,control}/`
  - `src/` mirroring `include/flux/`
  - `tests/{unit,integration,concurrency,fuzz,failure}/`
  - `benchmarks/`, `configs/`, `proto/`, `examples/backend-services/`, `deployments/{docker,kubernetes}/`, `docs/adr/`
- [x] **Build System (`CMakeLists.txt` & `CMakePresets.json`):**
  - Configure C++20 (`-Wall -Wextra -Wpedantic`), `CMAKE_EXPORT_COMPILE_COMMANDS ON`, Ninja generator.
  - Add CMake presets: `debug`, `release`, `asan-ubsan` (`-fsanitize=address,undefined`), `tsan` (`-fsanitize=thread`).
- [x] **Formatting & CI:** Add `.clang-format`, `.clang-tidy`, and a GitHub Actions workflow running Debug + ASan/UBSan + TSan + GoogleTest on every push.

### Exit Criteria
- `cmake --preset debug && cmake --build --preset debug` compiles a minimal `fluxgateway` target cleanly and `ctest` runs a smoke test.

---

## Milestone 1: `v0.1` — Core Infrastructure & Networking Foundation (Weeks 1–3)

**Goal:** Build RAII primitives, a bounded thread pool, reusable buffers, timers, and a multi-reactor `epoll` TCP engine.

### Step 1.1 — Core C++ Primitives (`include/flux/core/`, `src/core/`)
- [ ] **`FileDescriptor`:** Move-only RAII wrapper (`get()`, `valid()`, `release()`, `reset()`).
- [ ] **`Buffer` & `RingBuffer`:** Byte buffer with `append()`, `readable()` (`std::span<const char>`), `consume()`, `reserve()`, `clear()`.
- [ ] **`ThreadPool`:** Fixed worker threads, bounded task queue, rejection policy when full, `std::future` support, graceful shutdown, exception safety, and queue depth metrics.
- [ ] **`TimerQueue`:** Min-heap timer scheduler using `std::chrono::steady_clock` (supports cancellation and injectable clock).

### Step 1.2 — Concurrency Baselines (Learning & Benchmarking)
- [ ] Implement 3 throwaway/benchmark echo server baselines in `benchmarks/` or `examples/`:
  1. Sequential blocking TCP server
  2. Thread-per-connection server
  3. Blocking thread-pool server
- [ ] Record baseline RPS and latency under `wrk` / `ab` / custom TCP load script.

### Step 1.3 — `epoll` Reactor & Multi-Reactor Engine (`include/flux/network/`, `src/network/`)
- [ ] **`Socket`:** Nonblocking TCP socket wrapper (`accept4` with `SOCK_NONBLOCK | SOCK_CLOEXEC`, `SO_REUSEADDR`, `SO_REUSEPORT`, `TCP_NODELAY`).
- [ ] **`EpollPoller`:** Wrapper around `epoll_create1`, `epoll_ctl`, `epoll_wait` (start level-triggered, then migrate to edge-triggered `EPOLLET` draining until `EAGAIN`).
- [ ] **`Connection`:** Owns client `FileDescriptor`, input/output `Buffer`s, partial read/write handling, idle timeout, and safe cleanup/generation IDs.
- [ ] **`EventLoop`:** Single-thread loop running `epoll_wait` -> dispatch I/O -> `processExpiredTimers()` -> `processPendingTasks()` (woken via `eventfd`).
- [ ] **`TcpServer` (Multi-Reactor):** Dedicated acceptor (or `SO_REUSEPORT` reactors) distributing connections to $N$ `EventLoop` threads; each reactor owns its connections lock-free.

### Verification & Deliverables
- Unit tests: `fileDescriptorTest.cpp`, `bufferTest.cpp`, `threadPoolTest.cpp`, `timerQueueTest.cpp`.
- Concurrency/Leak test: 10,000 concurrent echo connections under ASan + Valgrind with zero FD leaks and bounded memory.
- Benchmark: Compare 1, 2, 4, 8, 16 reactors against the blocking baselines.
- ADR: `docs/adr/001-choose-reactor-model.md`.

---

## Milestone 2: `v0.2` — HTTP/1.1 Engine & Basic Reverse Proxy (Weeks 4–5)

**Goal:** Parse HTTP/1.1 incrementally, route requests by path, and forward them to upstream services over persistent connections.

### Step 2.1 — HTTP Protocol Engine (`include/flux/http/`, `src/http/`)
- [ ] **`HttpRequest` & `HttpResponse`:** Method, target, version, `std::vector<HttpHeader>` (preserving repeated headers), body buffer.
- [ ] **`HttpParser`:** Incremental state machine (`RequestLine`, `Headers`, `FixedLengthBody`, `ChunkSize`, `ChunkData`, `ChunkTerminator`, `Trailers`, `Complete`, `Error`).
  - Enforce RFC 9112 strict framing (reject ambiguous `Content-Length` + `Transfer-Encoding`, invalid header chars).
  - Enforce hard limits on request-line length, header count, total header bytes, and body size.
- [ ] **`HttpSerializer`:** Serialize outbound requests to upstreams and responses to clients.

### Step 2.2 — Routing Engine (`include/flux/routing/`, `src/routing/`)
- [ ] **`Route` & `RouteTrie`:** Path-segment Trie supporting exact match, longest prefix match, parameterized segments, method/host/header matching, and deterministic precedence (`Exact -> Longest Prefix -> Parameterized -> Regex -> Default -> 404`).
- [ ] **`Router`:** `addRoute()`, `removeRoute()`, `match(HttpRequest)`.

### Step 2.3 — Basic Upstream Forwarding (`include/flux/upstream/`, `src/upstream/`)
- [ ] Nonblocking upstream `Connection` integration inside the reactor `EventLoop`.
- [ ] Header sanitization & forwarding: generate `X-Request-ID`, manage `X-Forwarded-For` (trusted proxy boundary), `X-Forwarded-Proto`, `Via: 1.1 FluxGateway`, and strip hop-by-hop `Connection` headers.
- [ ] HTTP/1.1 persistent (`keep-alive`) connections on both client and upstream sides.

### Verification & Deliverables
- Unit tests: `httpParserTest.cpp` (fragmented TCP reads, pipelined requests, malformed inputs), `routerTest.cpp`.
- Fuzz test: `tests/fuzz/httpParserFuzz.cpp` with `libFuzzer` (run 1M+ iterations).
- Integration test: Route `GET`/`POST` requests via `curl` to 2+ mock backend services in `examples/backend-services/`.
- ADR: `docs/adr/003-http-parser-selection.md`.

---

## Milestone 3: `v0.3` — Load Balancing & Upstream Connection Pooling (Weeks 6–7)

> **First Major Portfolio Milestone:** A multithreaded C++ reverse proxy with pluggable load balancing and connection reuse.

### Step 3.1 — Load Balancing (`include/flux/loadbalancer/`, `src/loadbalancer/`)
- [ ] **`Backend` & `UpstreamCluster`:** Track `id`, `host`, `port`, `weight`, `std::atomic<bool> healthy`, `std::atomic<int> activeRequests`.
- [ ] **`LoadBalancer` Strategy Interface:** `select(std::span<const BackendPtr>)`.
- [ ] Implement algorithms:
  - `RoundRobin` (with healthy-backend snapshot optimization)
  - `WeightedRoundRobin` (smooth weighted round robin)
  - `LeastConnections` (and Power of Two Choices)
  - `ConsistentHash` (virtual-node ring for session affinity / cache locality)

### Step 3.2 — Upstream Connection Pool (`src/upstream/connectionPool.cpp`)
- [ ] Per-reactor `ConnectionPool` (lock-free per worker thread) with:
  - `asyncAcquire(backend, callback)`
  - `release(connection)` (only after full HTTP response consumed & keep-alive valid)
  - `discard(connection)`
  - `evictExpiredConnections()` (idle timeout)
  - Max connections per backend + bounded pending-request queue.

### Verification & Deliverables
- Unit tests: `roundRobinTest.cpp`, `weightedRoundRobinTest.cpp`, `leastConnectionsTest.cpp`, `consistentHashTest.cpp`, `connectionPoolTest.cpp`.
- Benchmark: Measure latency and RPS with connection pooling enabled vs. disabled.
- ADR: `docs/adr/002-per-reactor-connection-pools.md`.

---

## Milestone 4: `v0.4` — Middleware, Rate Limiting, Caching & Backpressure (Weeks 8–9)

**Goal:** Add extensible request-processing policies and protect gateway memory under overload.

### Step 4.1 — Middleware Pipeline (`include/flux/middleware/`, `src/middleware/`)
- [ ] **`Middleware` & `MiddlewareChain`:** Chain of Responsibility (`handle(RequestContext&, NextHandler)`).
- [ ] Order: `RequestID -> AccessLog -> Auth -> Authz -> RateLimit -> Cache -> UpstreamProxy`.

### Step 4.2 — Rate Limiting & Backpressure (`include/flux/ratelimit/`, `src/ratelimit/`)
- [ ] **`TokenBucket`:** Capacity, refill rate, thread-safe/per-reactor accounting, idle-bucket eviction.
- [ ] **`SlidingWindow`:** Sliding window counter for smooth quota enforcement.
- [ ] **Multi-dimensional policies:** Global, per-IP, per-user, per-route; return `429 Too Many Requests` with `Retry-After`.
- [ ] **Backpressure:** High/low-watermark thresholds on connection buffers to pause/resume `EPOLLIN` reads; bounded upstream pending queues; return `503 Service Unavailable` when overloaded.

### Step 4.3 — Response Caching (`include/flux/cache/`, `src/cache/`)
- [ ] **`LruCache`:** $O(1)$ unordered map + doubly linked list, TTL expiration, byte-based capacity, max object size, sharded buckets to reduce lock contention.
- [ ] **`ResponseCache`:** Cache key `(host, normalized_target, method, Vary headers)`, eligible public `GET` responses, `Cache-Control` (`public`, `max-age`, `no-store`, `private`), `ETag` / `If-None-Match` revalidation, and request coalescing (single-flight) to prevent cache stampedes.

### Verification & Deliverables
- Unit tests: `tokenBucketTest.cpp`, `slidingWindowTest.cpp`, `lruCacheTest.cpp`, `responseCacheTest.cpp` (using injectable mock clock).
- Overload test: Flood gateway beyond backend capacity and verify bounded RAM and `429`/`503` responses.
- ADR: `docs/adr/005-cache-sharding.md`.

---

## Milestone 5: `v0.5` — Fault Tolerance, Resilience & Security (Weeks 10–11)

**Goal:** Harden the gateway against backend failures, slow networks, and untrusted clients.

### Step 5.1 — Health Checks, Circuit Breaker, Retries & Timeouts (`include/flux/resilience/`, `src/resilience/`)
- [ ] **`HealthChecker`:** Active periodic HTTP/TCP probes + passive traffic observation with configurable `failureThreshold` and `successThreshold`.
- [ ] **`CircuitBreaker`:** `Closed` / `Open` / `Half-Open` state machine with rolling failure window, cooldown timer, and limited half-open probe requests.
- [ ] **`RetryPolicy` & `TimeoutManager`:**
  - Absolute request deadline propagated across upstream attempts (`connectMs`, `requestHeaderMs`, `upstreamResponseMs`, `totalRequestMs`).
  - Exponential backoff with jitter ($d_n = \min(d_{\max}, d_0 \cdot 2^n)$), retry budget, and safe/idempotent-methods-only guard (`GET`, `HEAD`, or explicit idempotency).
  - **Bulkhead:** Per-upstream-cluster connection/queue budgets so one failing service cannot starve others.

### Step 5.2 — Security & TLS (`include/flux/tls/`, `include/flux/security/`)
- [ ] **TLS Termination (OpenSSL):** TLS 1.2/1.3, nonblocking SSL handshake in `EventLoop`, SNI certificate selection, upstream HTTPS verification, optional mTLS.
- [ ] **Authentication & RBAC:** API key validation and JWT verification (`jwt-cpp` / OpenSSL validating signature, algorithm, `iss`, `aud`, `exp`, `nbf`); route-level role enforcement.
- [ ] **Graceful Shutdown:** Handle `SIGINT`/`SIGTERM`, stop accepting new connections, mark `/health/ready` false, drain in-flight requests up to a grace period, then exit cleanly.

### Verification & Deliverables
- Failure injection tests (`tests/failure/`): Use `tc netem` or Toxiproxy to inject latency, packet loss, and killed backends; verify healthy services stay unaffected.
- Security tests: Invalid JWTs, expired certs, Slowloris slow-header timeouts, oversized payloads.
- ADRs: `docs/adr/006-retry-and-timeout-policy.md`, `docs/SECURITY.md`, `docs/FAILURE_MODES.md`.

---

## Milestone 6: `v0.6` — Hot Reload, Service Discovery & Distributed Control Plane (Weeks 12–13)

**Goal:** Support zero-downtime config updates, dynamic service discovery, and horizontal scaling across multiple gateway instances.

### Step 6.1 — Configuration & Hot Reload (`include/flux/config/`, `src/config/`)
- [ ] Parse `configs/gateway.yaml` using `yaml-cpp` into an immutable `GatewayConfig` struct.
- [ ] **`ConfigManager`:** Validate new config -> build `std::shared_ptr<const GatewayConfig>` -> atomic `store()` swap. Requests hold a snapshot for their lifetime; removed upstreams drain gracefully.

### Step 6.2 — Service Discovery (`include/flux/discovery/`, `src/discovery/`)
- [ ] **`ServiceRegistry`:** Static YAML endpoints -> periodic DNS resolution -> dynamic registration API with heartbeat leases (and optional etcd/Consul backend).

### Step 6.3 — Distributed Control Plane (`proto/controlPlane.proto`, `apps/control-plane/`)
- [ ] Define `ControlPlane` gRPC service (`RegisterGateway`, `WatchConfig` stream, `ReportConfigStatus` ACK/NACK, `Heartbeat`).
- [ ] Implement `apps/control-plane/main.cpp` (persisting versioned configs, optionally backed by `etcd`).
- [ ] Implement `ControlPlaneClient` in `fluxgateway` to stream updates, validate locally, atomically activate, and fall back to last-known-good config if control plane disconnects.
- [ ] Optional: Redis-backed `DistributedLimiter` for cluster-wide rate limits (with local fallback if Redis is down).

### Verification & Deliverables
- Integration test: Run 2+ `fluxgateway` instances behind a local LB, push a route update via control plane, verify 0 dropped requests and eventual consistency; kill control plane and verify data plane continues serving.
- ADRs: `docs/adr/004-immutable-config-snapshots.md`, `docs/adr/007-distributed-rate-limiting.md`.

---

## Milestone 7: `v1.0` — Observability, CLI, Benchmarking & Portfolio Release (Weeks 14–16)

**Goal:** Production-grade observability, administration tooling, rigorous benchmarking, containerized deployment, and complete documentation.

### Step 7.1 — Observability & Admin API (`include/flux/telemetry/`, `src/telemetry/`)
- [ ] **Prometheus (`/metrics`):** Expose `flux_http_requests_total`, `flux_http_request_duration_seconds`, `flux_active_connections`, `flux_upstream_*`, `flux_cache_*`, `flux_rate_limit_rejected_total`, `flux_circuit_breaker_state`, `flux_config_version`, `flux_event_loop_lag_seconds` with bounded labels.
- [ ] **Structured JSON Logging (`spdlog`):** Emit `timestamp`, `level`, `requestId`, `method`, `route`, `statusCode`, `latencyMs`, `upstream`, `backend`, `cacheStatus`, `retryCount` (with sensitive header redaction).
- [ ] **Admin API (bound to `127.0.0.1:8081`):** `/health/live`, `/health/ready`, `/admin/config` (redacted), `/admin/config/reload`, `/admin/routes`, `/admin/upstreams`, `/admin/connections`, `/admin/cache/stats`, `DELETE /admin/cache`, `POST /admin/drain`.

### Step 7.2 — Administration CLI (`apps/fluxctl/main.cpp`)
- [ ] Implement `fluxctl` subcommands: `status`, `routes list`, `upstreams list`, `config validate <file>`, `config reload <file>`, `metrics`, `cache clear`, `gateway drain`.

### Step 7.3 — Full Benchmarking & Profiling
- [ ] Run `wrk` and `k6` experiments isolating: blocking vs. `epoll`, 1–16 reactors, pooling on/off, cache hit/miss, memory pool vs. `malloc`, HTTP vs. HTTPS, and Nginx baseline.
- [ ] Profile CPU hotspots with `perf` + FlameGraph and allocations with `heaptrack`.
- [ ] Populate `docs/BENCHMARKS.md` with measured RPS, P50, P99, CPU, and RAM.

### Step 7.4 — Containerization & Documentation
- [ ] Create `Dockerfile` (multi-stage C++ build) and `docker-compose.yml` (control plane, 2+ gateway instances, mock backends, Prometheus, Grafana).
- [ ] Complete `README.md`, `docs/ARCHITECTURE.md`, `docs/LOW_LEVEL_DESIGN.md`, `docs/NETWORKING.md`, `docs/CONCURRENCY_MODEL.md`, `docs/CAPACITY_PLANNING.md`, `docs/DEPLOYMENT.md`.

### Final `v1.0` Release Criteria
- All unit, integration, concurrency, fuzz, and failure-injection tests pass under Debug, Release, ASan/UBSan, and TSan.
- `docker compose up` launches the full distributed stack with live Grafana dashboards.
- All benchmarks and ADRs are documented with real measured numbers.
