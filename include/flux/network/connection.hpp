#pragma once

#include "flux/core/buffer.hpp"
#include "flux/core/timerQueue.hpp"
#include "flux/network/socket.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <string_view>

namespace flux::network {

class EventLoop;
class Connection;
using ConnectionPtr = std::shared_ptr<Connection>;

/// Nonblocking TCP connection owned by a single EventLoop thread.
class Connection : public std::enable_shared_from_this<Connection> {
public:
    enum class State { Connected, Disconnecting, Disconnected };

    using MessageCallback = std::function<void(const ConnectionPtr&, core::Buffer&)>;
    using CloseCallback = std::function<void(const ConnectionPtr&)>;

    Connection(EventLoop* loop, uint64_t id, Socket socket, std::string peerIp, uint16_t peerPort);
    ~Connection();

    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;

    void start();
    void send(std::string_view data);
    void send(std::span<const char> data);
    void shutdown();
    void forceClose();

    void setMessageCallback(MessageCallback cb) { onMessage_ = std::move(cb); }
    void setCloseCallback(CloseCallback cb) { onClose_ = std::move(cb); }

    uint64_t id() const noexcept { return id_; }
    EventLoop* loop() const noexcept { return loop_; }
    const std::string& peerIp() const noexcept { return peerIp_; }
    uint16_t peerPort() const noexcept { return peerPort_; }
    State state() const noexcept { return state_; }

private:
    void handleEvent(uint32_t events);
    void handleRead();
    void handleWrite();
    void handleClose();
    void sendInLoop(const char* data, size_t size);

    EventLoop* loop_;
    uint64_t id_;
    Socket socket_;
    std::string peerIp_;
    uint16_t peerPort_;
    State state_ = State::Connected;
    uint32_t currentEvents_ = 0;

    core::Buffer inputBuffer_;
    core::Buffer outputBuffer_;

    MessageCallback onMessage_;
    CloseCallback onClose_;
};

} // namespace flux::network
