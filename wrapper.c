//wrapper.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <time.h>
#include "wrapper.h"

int Socket(int famiglia, int tipo, int protocollo)
{
    int n;

    if((n=socket(famiglia, tipo, protocollo)) <0)
    {
        perror("Errore socket!\n");
        exit(-1);
    }

    return n;
}

int Connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen)
{
    if(connect(sockfd, addr, addrlen) <0)
    {
        perror("Errore connect!\n");
        exit(-1);
    }
}

int Bind(int sockfd, const struct sockaddr *servaddr, socklen_t addrlen)
{
    if(bind(sockfd, servaddr, addrlen) <0)
    {
        perror("Errore bind!\n");
        exit(-1);
    }
}

int Listen(int sockfd, int lunghezza_coda)
{
    if(listen(sockfd, lunghezza_coda) <0)
    {
        perror("Errore listen!\n");
        exit(-1);
    }
}

int Accept(int sockfd, struct sockaddr *restrict clientaddr, socklen_t *restrict addr_dim)
{
    int n;

    if((n=accept(sockfd, clientaddr, addr_dim)) <0)
    {
        perror("Errore accept!\n");
        exit(-1);
    }

    return n;
}
