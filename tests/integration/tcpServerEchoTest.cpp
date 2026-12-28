#include "flux/network/eventLoop.hpp"
#include "flux/network/tcpServer.hpp"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cassert>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

int connectLocal(uint16_t port) {
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    assert(fd >= 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    assert(::inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr) == 1);
    assert(::connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0);
    return fd;
}

void sendAll(int fd, const std::string& msg) {
    size_t sent = 0;
    while (sent < msg.size()) {
        const ssize_t n = ::send(fd, msg.data() + sent, msg.size() - sent, 0);
        assert(n > 0);
        sent += static_cast<size_t>(n);
    }
}

std::string recvExact(int fd, size_t len) {
    std::string out(len, '\0');
    size_t got = 0;
    while (got < len) {
        const ssize_t n = ::recv(fd, out.data() + got, len - got, 0);
        assert(n > 0);
        got += static_cast<size_t>(n);
    }
    return out;
}

} // namespace

int main() {
    flux::network::EventLoop baseLoop;
    flux::network::TcpServer server(&baseLoop, "127.0.0.1", 0, 4, 1024);

    server.setMessageCallback([](const flux::network::ConnectionPtr& conn, flux::core::Buffer& buf) {
        const auto view = buf.readableView();
        conn->send(view);
        buf.consume(view.size());
    });

    assert(server.start());
    const uint16_t port = server.listeningPort();
    assert(port > 0);

    std::thread loopThread([&baseLoop]() { baseLoop.run(); });

    // Launch 16 concurrent clients sending 16 KiB each
    constexpr int kClients = 16;
    const std::string payload(16384, 'F');
    std::vector<std::thread> clients;
    clients.reserve(kClients);

    for (int i = 0; i < kClients; ++i) {
        clients.emplace_back([port, &payload]() {
            int fd = connectLocal(port);
            sendAll(fd, payload);
            const std::string echoed = recvExact(fd, payload.size());
            assert(echoed == payload);
            ::close(fd);
        });
    }

    for (auto& t : clients) {
        t.join();
    }

    baseLoop.runInLoop([&]() {
        server.stop();
        baseLoop.stop();
    });
    loopThread.join();

    std::cout << "tcpServerEchoTest passed\n";
    return 0;
}
