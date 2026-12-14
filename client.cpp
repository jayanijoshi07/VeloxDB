
#include <iostream>
#include <vector>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "protocol.h"

bool send_batch(int client_fd, const std::vector<std::string>& messages) {
    for (const std::string& message : messages) {
        if (!send_message(client_fd, message)) {
            std::cerr << "send_message() failed.\n";
            return false;
        }
    }

    for (std::size_t i = 0; i < messages.size(); ++i) {
        std::string response;

        if (!receive_message(client_fd, response)) {
            std::cerr << "receive_message() failed.\n";
            return false;
        }

        std::cout << "Server: " << response << '\n';
    }

    return true;
}

int main() {
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (client_fd == -1) {
        perror("socket");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(1234);

    int ip_result = inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (ip_result != 1) {
        std::cerr << "IP conversion failed.\n";
        close(client_fd);
        return 1;
    }

    if (connect(client_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) == -1) {
        perror("connect");
        close(client_fd);
        return 1;
    }

    std::vector<std::string> messages;
    std::string message;

    std::cout << "Enter messages one by one.\n";
    std::cout << "Type 'send' to send the batch, or 'exit' to quit.\n\n";

    while (true) {
        std::cout << "> ";

        if (!std::getline(std::cin, message)) break;

        if (message == "send") {
            if (!send_batch(client_fd, messages)) break;
            messages.clear();
            continue;
        }

        if (message == "exit") break;

        messages.push_back(message);
    }

    if (!messages.empty()) send_batch(client_fd, messages);

    close(client_fd);
    return 0;
}
