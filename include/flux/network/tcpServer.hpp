#pragma once

#include "flux/network/connection.hpp"
#include "flux/network/eventLoop.hpp"
#include "flux/network/socket.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

namespace flux::network {

/// Multi-reactor nonblocking TCP server.
/// Acceptor runs on baseLoop_; connections are distributed round-robin across worker loops.
class TcpServer {
public:
    TcpServer(
        EventLoop* baseLoop,
        std::string_view host,
        uint16_t port,
        size_t numReactors = 4,
        size_t maxConnections = 10000);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    bool start();
    void stop();

    void setMessageCallback(Connection::MessageCallback cb) { onMessage_ = std::move(cb); }
    void setConnectionCallback(std::function<void(const ConnectionPtr&)> cb) {
        onConnect_ = std::move(cb);
    }

    uint16_t listeningPort() const;
    size_t activeConnections() const noexcept {
        return activeConnections_.load(std::memory_order_relaxed);
    }

private:
    struct WorkerReactor {
        std::unique_ptr<EventLoop> loop;
        std::thread thread;
        std::unordered_map<uint64_t, ConnectionPtr> connections;
    };

    void handleAccept(uint32_t events);
    void removeConnection(const ConnectionPtr& conn, size_t reactorIdx);

    EventLoop* baseLoop_;
    std::string host_;
    uint16_t port_;
    size_t numReactors_;
    size_t maxConnections_;

    Socket listenSocket_;
    std::atomic<bool> started_{false};
    std::atomic<uint64_t> nextConnId_{1};
    std::atomic<size_t> nextReactorIdx_{0};
    std::atomic<size_t> activeConnections_{0};

    std::vector<std::unique_ptr<WorkerReactor>> reactors_;
    std::unordered_map<uint64_t, ConnectionPtr> baseConnections_;

    Connection::MessageCallback onMessage_;
    std::function<void(const ConnectionPtr&)> onConnect_;
};

} // namespace flux::network
