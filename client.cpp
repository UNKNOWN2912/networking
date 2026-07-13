#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netdb.h>
#include <print>
#include <thread>

const char *port = "3000";

void processSent(int sockfd)
{
    char buffer[512];
    while (true)
    {
        std::cin.getline(buffer, 512);
        send(sockfd, buffer, 512, 0);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::println("usage: client <server ip address>");
        return 1;
    }

    std::string serverAddress = argv[1];

    addrinfo hints = {};
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_family = AF_INET;
    // hints.ai_flags = AI_PASSIVE;

    addrinfo *lists = nullptr;

    if (getaddrinfo(serverAddress.data(), port, &hints, &lists) != 0)
    {
        std::println("failed to get server address info");
        return 1;
    }

    serverAddress.resize(INET_ADDRSTRLEN);

    int sockfd = -1;
    addrinfo info;
    for (addrinfo *p = lists; p != nullptr; p = p->ai_next)
    {
        inet_ntop(AF_INET, p->ai_addr, serverAddress.data(), INET_ADDRSTRLEN);
        std::println("addresses: {}", serverAddress);

        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1)
        {
            std::println("failed to create socket from addrinfo");
            return 1;
        }

        info = *p;
    }

    if (connect(sockfd, info.ai_addr, info.ai_addrlen) != 0)
    {
        std::println("failed to connect to server");
        return 1;
    }

    char *name = getenv("USER");

    char buffer[512];
    memset(buffer, 0, 512);
    memcpy(buffer, name, strlen(name));

    send(sockfd, buffer, 512, 0);

    std::thread recieverThread(processSent, sockfd);

    while (true)
    {
        recv(sockfd, buffer, 512, 0);
        std::println("{}", buffer);
    }

    return 0;
}