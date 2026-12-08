# FluxGateway

A high-performance, multithreaded, distributed API gateway and reverse proxy built from scratch in modern C++20.

## Build & Test (Linux / WSL2)

```bash
# Configure & build (Debug)
cmake --preset debug
cmake --build --preset debug

# Run tests
ctest --preset debug

# Run the gateway
./build/debug/fluxgateway
```

Available CMake presets: `debug`, `release`, `asan-ubsan`, `tsan`.

## Documentation

- [Implementation Plan](plan.md)
- [Architecture & Design Reference](reference.md)
