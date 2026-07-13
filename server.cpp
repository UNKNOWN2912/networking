#include <arpa/inet.h>
#include <cstring>
#include <netdb.h>
#include <print>
#include <thread>
#include <unistd.h>
#include <vector>

const char *port = "3000";

void processReciever(int sockfd)
{
    char data[512];
    while (true)
    {
        recv(sockfd, data, 512, 0);
        std::println("reciever: {}", data);
        send(sockfd, data, 512, 0);

        memset(data, 0, 512);
    }
}

struct Client
{
    int sockfd = -1;
    sockaddr addr;
    std::string name = "Untitled";

    char buffer[512];
};

std::vector<Client> clients;

int main()
{
    addrinfo hints = {};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    addrinfo *lists = nullptr;

    if (getaddrinfo(nullptr, port, &hints, &lists) != 0)
    {
        std::println("getaddrinfo error: nullptr domain, port {}", port);
        return -1;
    }

    std::string serverAddress;
    serverAddress.resize(INET_ADDRSTRLEN);

    int sockfd = -1;

    addrinfo info = {};

    for (addrinfo *p = lists; p != nullptr; p = p->ai_next)
    {
        inet_ntop(AF_INET, p->ai_addr, serverAddress.data(), INET_ADDRSTRLEN);
        std::println("addresses: {}", serverAddress);

        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd == -1)
        {
            std::println("failed to open a socket");
            return 1;
        }

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) != 0)
        {
            std::println("failed to bind socket to server address");
            return 1;
        }

        if (errno == EADDRINUSE)
        {
            std::println("port in use");
            return 1;
        }

        info = *p;

        break;
    }

    inet_ntop(AF_INET, info.ai_addr, serverAddress.data(), INET_ADDRSTRLEN);
    std::println("server address: {}", serverAddress);

    freeaddrinfo(lists);

    if (listen(sockfd, 10) != 0)
    {
        std::println("listen failed");
        return 1;
    }

    for (int i = 0; i < 2; i++)
    {
        sockaddr addr;
        socklen_t addrLen = 0;
        int newSockFd = accept(sockfd, &addr, &addrLen);
        if (newSockFd == -1)
        {
            std::println("failed to accept new connection");
        }

        char name[512];
        recv(newSockFd, name, 512, 0);

        Client client;
        client.addr = addr;
        client.sockfd = newSockFd;
        client.name = name;
        std::println("server: {} connected", client.name);
        clients.push_back(client);
    }

    while (true)
    {
        for (Client &client : clients)
        {
            int byteRecieved = recv(client.sockfd, client.buffer, 512, MSG_DONTWAIT);
            if (byteRecieved > 0)
            {
                std::println("recieved: {} {}", client.name, client.buffer);
                for (int i = 0; i < clients.size(); i++)
                {
                    if (client.sockfd == clients[i].sockfd)
                    {
                        continue;
                    }

                    send(clients[i].sockfd, std::format("{}: {}", client.name, client.buffer).c_str(), 512,
                         MSG_DONTWAIT);
                }
            }
        }
    }

    std::println("finished");

    return 0;
}