#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <print>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define PORT "3490"
#define BACKLOG 10

void sigchld_handler(int s)
{
    int savedErrno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0)
    {
    }
    errno = savedErrno;
}

void *getInAddr(sockaddr *sockaddr)
{
    if (sockaddr->sa_family == AF_INET)
    {
        return &((sockaddr_in *)sockaddr)->sin_addr;
    }

    return &((sockaddr_in6 *)sockaddr)->sin6_addr;
}

int main()
{
    int sockfd, newFd;

    struct addrinfo hints = {}, *servInfo, *p;
    struct sockaddr_storage theirAddr;
    socklen_t sinSize;
    struct sigaction sigAction;
    int yes = 1;
    char s[INET6_ADDRSTRLEN];
    int rv;

    memset(&hints, 0, sizeof(hints));

    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if ((rv = getaddrinfo(NULL, PORT, &hints, &servInfo) != 0))
    {
        std::println("getaddrinfo: {}", gai_strerror(rv));
        return 1;
    }

    for (p = servInfo; p != nullptr; p = p->ai_next)
    {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1)
        {
            std::println("server: socket");
            continue;
        }

        std::println("sockid: {}", sockfd);

        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) == -1)
        {
            std::println("setsockopt");
            return 1;
        }

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) == -1)
        {
            close(sockfd);
            std::println("server: bind");
            continue;
        }

        break;
    }

    freeaddrinfo(servInfo);

    if (p == nullptr)
    {
        std::println("server: Failed to bind");
        return 1;
    }

    if (listen(sockfd, BACKLOG) == -1)
    {
        perror("listen");
        return 1;
    }

    sigAction.sa_handler = sigchld_handler;
    sigemptyset(&sigAction.sa_mask);
    sigAction.sa_flags = SA_RESTART;
    if (sigaction(SIGCHLD, &sigAction, NULL) == -1)
    {
        std::println("sigaction");
        return 1;
    }

    std::println("server: waiting for connections");

    while (true)
    {
        sinSize = sizeof(theirAddr);
        newFd = accept(sockfd, (sockaddr *)&theirAddr, &sinSize);
        if (newFd == -1)
        {
            std::println("accept");
            continue;
        }

        inet_ntop(theirAddr.ss_family, getInAddr((sockaddr *)&theirAddr), s, sizeof(s));

        std::println("server: got connection from: {}", s);

        if (!fork())
        {
            close(sockfd);
            if (send(newFd, "Hello world", 13, 0) == -1)
            {
                std::println("send");
            }
            close(newFd);
            return 0;
        }

        close(newFd);
    }

    return 0;
}