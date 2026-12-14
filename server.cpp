
#include <iostream>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <cstdio>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include "protocol.h"
#include "ring_buffer.h"

constexpr std::size_t BUFFER_CAPACITY = static_cast<std::size_t>(MAX_MESSAGE_SIZE) + 4;
constexpr std::size_t READ_CHUNK_SIZE = 16384;

struct Client {
    int fd;
    RingBuffer incoming;
    RingBuffer outgoing;
    bool read_eof;
    bool dead;
};

bool set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) return false;
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK) != -1;
}

bool initialize_client(Client& client, int fd) {
    client.fd = fd;
    client.read_eof = false;
    client.dead = false;

    if (!ring_buffer_init(client.incoming, BUFFER_CAPACITY)) return false;

    if (!ring_buffer_init(client.outgoing, BUFFER_CAPACITY)) {
        ring_buffer_destroy(client.incoming);
        return false;
    }

    return true;
}

void destroy_client(Client& client) {
    close(client.fd);
    ring_buffer_destroy(client.incoming);
    ring_buffer_destroy(client.outgoing);
}

bool process_messages(Client& client) {
    while (ring_buffer_size(client.incoming) >= 4) {
        unsigned char header[4];

        if (!ring_buffer_peek(client.incoming, 0, reinterpret_cast<char*>(header), 4)) return false;

        uint32_t message_length = decode_length(header);

        if (message_length > MAX_MESSAGE_SIZE) return false;

        std::size_t frame_size = static_cast<std::size_t>(message_length) + 4;

        if (ring_buffer_size(client.incoming) < frame_size) break;

        std::size_t available = client.outgoing.capacity - ring_buffer_size(client.outgoing);

        if (available < frame_size) break;

        std::vector<char> frame(frame_size);

        if (!ring_buffer_peek(client.incoming, 0, frame.data(), frame_size)) return false;

        if (!ring_buffer_append(client.outgoing, frame.data(), frame_size)) return false;

        if (!ring_buffer_pop_front(client.incoming, frame_size)) return false;
    }

    return true;
}

void read_from_client(Client& client) {
    char buffer[READ_CHUNK_SIZE];

    while (!client.dead && !client.read_eof) {
        std::size_t available = client.incoming.capacity - ring_buffer_size(client.incoming);

        if (available == 0) break;

        std::size_t amount = std::min(available, sizeof(buffer));
        ssize_t bytes_received = recv(client.fd, buffer, amount, 0);

        if (bytes_received > 0) {
            if (!ring_buffer_append(client.incoming, buffer, static_cast<std::size_t>(bytes_received))) {
                client.dead = true;
                break;
            }

            if (!process_messages(client)) {
                client.dead = true;
                break;
            }

            continue;
        }

        if (bytes_received == 0) {
            client.read_eof = true;
            if (!process_messages(client)) client.dead = true;
            break;
        }

        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) break;

        client.dead = true;
        break;
    }
}

void write_to_client(Client& client) {
    char buffer[READ_CHUNK_SIZE];

    while (!client.dead) {
        std::size_t pending = ring_buffer_size(client.outgoing);

        if (pending == 0) break;

        std::size_t amount = std::min(pending, sizeof(buffer));

        if (!ring_buffer_peek(client.outgoing, 0, buffer, amount)) {
            client.dead = true;
            break;
        }

        ssize_t bytes_sent = send(client.fd, buffer, amount, MSG_NOSIGNAL);

        if (bytes_sent > 0) {
            if (!ring_buffer_pop_front(client.outgoing, static_cast<std::size_t>(bytes_sent))) {
                client.dead = true;
                break;
            }

            if (!process_messages(client)) {
                client.dead = true;
                break;
            }

            continue;
        }

        if (bytes_sent == -1 && errno == EINTR) continue;
        if (bytes_sent == -1 && (errno == EAGAIN || errno == EWOULDBLOCK)) break;

        client.dead = true;
        break;
    }
}

void cleanup_clients(std::vector<Client>& clients) {
    for (std::size_t i = 0; i < clients.size();) {
        bool finished = clients[i].read_eof && ring_buffer_size(clients[i].outgoing) == 0;

        if (clients[i].dead || finished) {
            destroy_client(clients[i]);
            clients.erase(clients.begin() + i);
        } else {
            ++i;
        }
    }
}

void accept_clients(int server_fd, std::vector<Client>& clients) {
    while (true) {
        int client_fd = accept(server_fd, nullptr, nullptr);

        if (client_fd == -1) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;
            perror("accept");
            break;
        }

        if (!set_nonblocking(client_fd)) {
            perror("setting client non-blocking");
            close(client_fd);
            continue;
        }

        Client client{};

        if (!initialize_client(client, client_fd)) {
            std::cerr << "Client buffer initialization failed.\n";
            close(client_fd);
            continue;
        }

        clients.push_back(client);
        std::cout << "Client connected: " << client_fd << '\n';
    }
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd == -1) {
        perror("socket");
        return 1;
    }

    int opt = 1;

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        perror("setsockopt");
        close(server_fd);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(1234);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 10) == -1) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    if (!set_nonblocking(server_fd)) {
        perror("setting server non-blocking");
        close(server_fd);
        return 1;
    }

    std::vector<Client> clients;
    std::cout << "Server listening on port 1234...\n";

    while (true) {
        for (Client& client : clients) {
            if (!client.dead && !process_messages(client)) client.dead = true;
        }

        cleanup_clients(clients);

        std::vector<pollfd> poll_fds;
        poll_fds.push_back({server_fd, POLLIN, 0});

        const std::size_t polled_client_count = clients.size();

        for (const Client& client : clients) {
            short events = 0;

            if (!client.read_eof && ring_buffer_size(client.incoming) < client.incoming.capacity) events |= POLLIN;
            if (ring_buffer_size(client.outgoing) > 0) events |= POLLOUT;

            poll_fds.push_back({client.fd, events, 0});
        }

        int ready = poll(poll_fds.data(), poll_fds.size(), -1);

        if (ready == -1) {
            if (errno == EINTR) continue;
            perror("poll");
            break;
        }

        if (poll_fds[0].revents & POLLIN) accept_clients(server_fd, clients);

        for (std::size_t i = 0; i < polled_client_count; ++i) {
            Client& client = clients[i];
            short events = poll_fds[i + 1].revents;

            if (events & (POLLERR | POLLNVAL)) {
                client.dead = true;
                continue;
            }

            if (events & (POLLIN | POLLHUP)) read_from_client(client);
            if (!client.dead && (events & POLLOUT)) write_to_client(client);
        }

        cleanup_clients(clients);
    }

    for (Client& client : clients) destroy_client(client);

    close(server_fd);
    return 0;
}
