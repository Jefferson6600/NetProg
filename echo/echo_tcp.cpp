#include <iostream>
#include <string>
#include <cstring>
#include <stdexcept>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>

namespace {

class Socket {
public:
    explicit Socket(int fd) : fd_(fd) {
        if (fd_ < 0) throw std::runtime_error("socket() failed");
    }
    ~Socket() { if (fd_ >= 0) ::close(fd_); }

    Socket(const Socket&)            = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept : fd_(other.fd_) { other.fd_ = -1; }
    Socket& operator=(Socket&& other) noexcept {
        if (this != &other) {
            if (fd_ >= 0) ::close(fd_);
            fd_ = other.fd_;
            other.fd_ = -1;
        }
        return *this;
    }

    [[nodiscard]] int get() const noexcept { return fd_; }
    void reset() noexcept { if (fd_ >= 0) { ::close(fd_); fd_ = -1; } }

private:
    int fd_;
};

constexpr int         kServerPort = 7777;
constexpr std::size_t kBufSize    = 4096;
constexpr int         kBacklog    = 10;

void serve_connection(int conn_fd) {
    Socket conn{conn_fd};
    char buf[kBufSize];
    while (true) {
        const ssize_t n = ::read(conn.get(), buf, sizeof(buf));
        if (n == 0) break;                 // клиент закрыл соединение
        if (n < 0) {
            std::cerr << "read() failed: " << std::strerror(errno) << '\n';
            break;
        }
        ssize_t sent = 0;
        while (sent < n) {
            const ssize_t m = ::write(conn.get(), buf + sent,
                                      static_cast<std::size_t>(n - sent));
            if (m < 0) {
                std::cerr << "write() failed: " << std::strerror(errno) << '\n';
                return;
            }
            sent += m;
        }
    }
}

} // namespace

int main() {
    try {
        Socket listen_fd{::socket(AF_INET, SOCK_STREAM, 0)};

        int opt = 1;
        if (::setsockopt(listen_fd.get(), SOL_SOCKET, SO_REUSEADDR,
                         &opt, sizeof(opt)) < 0) {
            throw std::runtime_error("setsockopt(SO_REUSEADDR) failed");
        }

        sockaddr_in addr{};
        addr.sin_family      = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        addr.sin_port        = htons(kServerPort);

        if (::bind(listen_fd.get(), reinterpret_cast<sockaddr*>(&addr),
                   sizeof(addr)) < 0) {
            throw std::runtime_error("bind() failed on port "
                                     + std::to_string(kServerPort));
        }
        if (::listen(listen_fd.get(), kBacklog) < 0) {
            throw std::runtime_error("listen() failed");
        }

        std::cout << "Echo server listening on port " << kServerPort
                  << "...\n";

        while (true) {
            sockaddr_in cliaddr{};
            socklen_t   clilen = sizeof(cliaddr);
            const int conn = ::accept(listen_fd.get(),
                                      reinterpret_cast<sockaddr*>(&cliaddr),
                                      &clilen);
            if (conn < 0) {
                std::cerr << "accept() failed: " << std::strerror(errno) << '\n';
                continue;
            }
            serve_connection(conn);   // однопоточная обработка, как и в C-версии
        }
    }
    catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }
}
