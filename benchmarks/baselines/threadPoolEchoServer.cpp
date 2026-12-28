#include "flux/core/fileDescriptor.hpp"
#include "flux/core/threadPool.hpp"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <memory>

namespace {

void handleClient(int rawFd) {
    flux::core::FileDescriptor clientFd(rawFd);
    char buffer[4096];
    ssize_t n = 0;
    while ((n = ::recv(clientFd.get(), buffer, sizeof(buffer), 0)) > 0) {
        ssize_t sent = 0;
        while (sent < n) {
            const ssize_t s = ::send(
                clientFd.get(), buffer + sent, static_cast<size_t>(n - sent), MSG_NOSIGNAL);
            if (s < 0 && errno == EINTR) {
                continue;
            }
            if (s <= 0) {
                break;
            }
            sent += s;
        }
        if (sent != n) {
            break;
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    const uint16_t port = (argc > 1) ? static_cast<uint16_t>(std::atoi(argv[1])) : 8080;
    const size_t workers = (argc > 2) ? static_cast<size_t>(std::atoi(argv[2])) : 8;

    flux::core::FileDescriptor serverFd(::socket(AF_INET, SOCK_STREAM, 0));
    if (!serverFd.valid()) {
        std::cerr << "socket() failed\n";
        return 1;
    }

    int opt = 1;
    ::setsockopt(serverFd.get(), SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(serverFd.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "bind() failed\n";
        return 1;
    }

    if (::listen(serverFd.get(), 1024) < 0) {
        std::cerr << "listen() failed\n";
        return 1;
    }

    flux::core::ThreadPool pool(workers, 1024);
    std::cout << "[ThreadPool(" << workers << ")] Listening on port " << port << '\n';

    while (true) {
        flux::core::FileDescriptor clientFd(::accept(serverFd.get(), nullptr, nullptr));
        if (!clientFd.valid()) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        const int rawFd = clientFd.release();
        if (!pool.trySubmit([rawFd]() { handleClient(rawFd); })) {
            ::close(rawFd);
        }
    }

    return 0;
}
