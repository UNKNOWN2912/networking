#include <stdio.h>

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <print>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT "3490"
#define MAXDATASIZE 100

void *getInAddr(sockaddr *sockAddr)
{
    if (sockAddr->sa_family == AF_INET)
    {
        return &((sockaddr_in *)sockAddr)->sin_addr;
    }

    return &((sockaddr_in6 *)sockAddr)->sin6_addr;
}

int main(int argc, char **argv)
{
    int sockfd, numbytes;
    char buf[MAXDATASIZE];
    struct addrinfo hints = {}, *servInfo, *p;
    int rv;
    char s[INET6_ADDRSTRLEN];

    if (argc != 2)
    {
        std::println("usage: client hostname");
        return -1;
    }

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    if ((rv = getaddrinfo(argv[1], PORT, &hints, &servInfo)) != 0)
    {
        std::println("getaddrinfo: {}", gai_strerror(rv));
        return 1;
    }

    for (p = servInfo; p != nullptr; p = p->ai_next)
    {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1)
        {
            std::println("client: socket");
            continue;
        }

        inet_ntop(p->ai_family, getInAddr((sockaddr *)p->ai_addr), s, sizeof(s));
        std::println("socket: {}", sockfd);
        std::println("client: attempting connection to {}", s);

        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == -1)
        {
            std::println("client: connect");
            close(sockfd);
            continue;
        }

        break;
    }

    if (p == NULL)
    {
        std::println("client: failed to connect");
        return 2;
    }

    inet_ntop(p->ai_family, getInAddr((sockaddr *)p->ai_addr), s, sizeof(s));

    std::println("client: connected to {}", s);

    freeaddrinfo(servInfo);

    if ((numbytes = recv(sockfd, buf, MAXDATASIZE - 1, 0)) == -1)
    {
        std::println("recv");
        return 2;
    }

    buf[numbytes] = 0;

    std::println("client: received {}", buf);

    close(sockfd);

    return 0;
}