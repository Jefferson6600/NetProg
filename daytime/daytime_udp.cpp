#include <iostream>
#include <string>
#include <string_view>
#include <cstring>
#include <stdexcept>
#include <chrono>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

namespace {

// RAII-обёртка для файлового дескриптора сокета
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

private:
    int fd_;
};

constexpr int         kServerPort = 13;
constexpr std::size_t kBufSize    = 1024;
constexpr int         kTimeoutSec = 3;

} // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <server_ip>\n";
        return EXIT_FAILURE;
    }
    const std::string_view server_ip{argv[1]};

    try {
        Socket sock{::socket(AF_INET, SOCK_DGRAM, 0)};

        // Таймаут приёма: UDP может потерять пакет
        timeval tv{};
        tv.tv_sec  = kTimeoutSec;
        tv.tv_usec = 0;
        if (::setsockopt(sock.get(), SOL_SOCKET, SO_RCVTIMEO,
                         &tv, sizeof(tv)) < 0) {
            throw std::runtime_error("setsockopt(SO_RCVTIMEO) failed");
        }

        sockaddr_in servaddr{};
        servaddr.sin_family = AF_INET;
        servaddr.sin_port   = htons(kServerPort);
        if (::inet_pton(AF_INET, server_ip.data(),
                        &servaddr.sin_addr) <= 0) {
            throw std::runtime_error("inet_pton() failed: bad IPv4 address");
        }

        // Отправляем пустой датаграм
        if (::sendto(sock.get(), nullptr, 0, 0,
                     reinterpret_cast<sockaddr*>(&servaddr),
                     sizeof(servaddr)) < 0) {
            throw std::runtime_error("sendto() failed");
        }

        char buf[kBufSize];
        const ssize_t n = ::recvfrom(sock.get(), buf, sizeof(buf) - 1,
                                     0, nullptr, nullptr);
        if (n < 0) {
            throw std::runtime_error("recvfrom() failed (timeout or error)");
        }
        buf[n] = '\0';

        std::cout << "Daytime response: " << buf;
        if (n == 0 || buf[n - 1] != '\n') std::cout << '\n';
    }
    catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
