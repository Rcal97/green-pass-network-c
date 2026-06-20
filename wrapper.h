//wrapper.h
#ifndef WRAPPER_H_INCLUDED
#define WRAPPER_H_INCLUDED
#include <sys/socket.h>

int Socket(int famiglia, int tipo, int protocollo);
int Connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
int Bind(int sockfd, const struct sockaddr *servaddr, socklen_t addrlen);
int Listen(int sockfd, int lunghezza_coda);
int Accept(int sockfd, struct sockaddr *restrict clientaddr, socklen_t *restrict addr_dim);

#endif // WRAPPER_H_INCLUDED
