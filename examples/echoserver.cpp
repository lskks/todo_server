#include <cerrno>
#include <cstddef>
#include <cstring>
#include <exception>
#include <iostream>
#include <string>
#include <string_view>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <system_error>

using SA = struct sockaddr;
const uint16_t port_number = 8080;
const int LISTENQ = 1024;
constexpr char ip_address[] = "127.0.0.1";

[[noreturn]] void throw_error(std::string_view msg) {
    const int err = errno;
    throw std::system_error(err, std::generic_category(), std::string(msg));
}

void writen(int sockfd, const char* buffer, std::size_t n) {
    while (n > 0) {
        ssize_t w = send(sockfd, buffer, n, MSG_NOSIGNAL);
        if (w < 0) {
            if (errno == EINTR)
                continue;

            throw_error("send");
        }
        buffer += w;
        n -= w;
    }
    
}

int create_listen_socket() {
    struct sockaddr_in servaddr{};
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0)
        throw_error("socket");

    servaddr.sin_family = AF_INET;
    servaddr.sin_port   = htons(port_number);

    int rc = inet_pton(AF_INET, ip_address, &servaddr.sin_addr);
    if (rc != 1) {
        if (rc == 0)
            throw std::invalid_argument("invalid IPv4 address");
        throw_error("inet_pton");
    }

    if (bind(listenfd, reinterpret_cast<SA*>(&servaddr), sizeof(servaddr)) < 0)
        throw_error("bind");

    if (listen(listenfd, LISTENQ) < 0)
        throw_error("listen");

    return listenfd;
}

int accept_client(int listenfd, sockaddr_in& cliaddr) {
    for (;;) {
        socklen_t len = sizeof(cliaddr);
        int connfd = accept(listenfd, reinterpret_cast<SA*>(&cliaddr), &len);
        if (connfd >= 0)
            return connfd;
        if (errno != EINTR && errno != ECONNABORTED)
            throw_error("accept");
    }
}

void log_connection(const sockaddr_in& cliaddr) {
    char client_ip[INET_ADDRSTRLEN];
    if (inet_ntop(AF_INET, &cliaddr.sin_addr, client_ip, sizeof(client_ip)) == nullptr)
        throw_error("inet_ntop");
    std::cout << "connection from " << client_ip
              << ", port number: " << ntohs(cliaddr.sin_port) << '\n';
}

void handle_connection(int sockfd) {
    char buff[1024];
    ssize_t n;

    while ((n = read(sockfd, buff, sizeof(buff))) != 0) {
        if (n < 0) {
            if (errno == EINTR)
                continue;
            throw_error("read");
        }
        writen(sockfd, buff, n);
    }
}

int main() {
    try {
        int listenfd = create_listen_socket();

        for (;;) {
            sockaddr_in cliaddr{};
            int connfd = accept_client(listenfd, cliaddr);
            try {
                log_connection(cliaddr);
                handle_connection(connfd);
            } catch (const std::exception& e) {
                std::cerr << "connection error: " << e.what() << std::endl;
            }
            close(connfd);
        }
    } catch (const std::exception& e) {
        std::cerr << "server error: " << e.what() << std::endl;
        return 1;
    }
}