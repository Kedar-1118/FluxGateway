#include "flux/core/version.hpp"
#include "flux/network/eventLoop.hpp"
#include "flux/network/tcpServer.hpp"

#include <csignal>
#include <iostream>

namespace {
flux::network::EventLoop* gLoop = nullptr;

void handleSignal(int) {
    if (gLoop != nullptr) {
        gLoop->stop();
    }
}
} // namespace

int main() {
    flux::network::EventLoop baseLoop;
    gLoop = &baseLoop;
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    flux::network::TcpServer server(&baseLoop, "0.0.0.0", 8080, 4, 10000);
    server.setMessageCallback(
        [](const flux::network::ConnectionPtr& conn, flux::core::Buffer& buf) {
            const auto view = buf.readableView();
            conn->send(view);
            buf.consume(view.size());
        });

    if (!server.start()) {
        std::cerr << "Failed to start FluxGateway on port 8080\n";
        return 1;
    }

    std::cout << "FluxGateway v" << flux::core::version() << " listening on port "
              << server.listeningPort() << '\n';
    baseLoop.run();
    server.stop();
    return 0;
}
