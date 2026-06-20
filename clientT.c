//clientT.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include "wrapper.h"

struct green_pass
{
    char cf[11];
    time_t scadenza;
    int servizio;
};

int main(int argc, char **argv)
{
    int sockFD;
    int n;
    struct sockaddr_in servaddr;
    struct green_pass GreenPass;
    char valido[] = "V";
    char non_valido[] = "I"

    if(argc != 4)
    {
        fprintf(stderr, "usage: %s <IPaddress> <TesseraSanitaria> <V oppure I>\n", argv[0]);
        exit(1);
    }

    if(strlen(argv[2]) != 20)
    {
        fprintf(stderr, "Tessera Sanitaria non valida\n");
        exit(1);
    }

    strcpy(GreenPass.cf, argv[2]);

    if(strcmp(argv[3], valido) == 0)
    {
        GreenPass.servizio = 1;
    }
    else if(strcmp(argv[3], non_valido) == 0)
    {
        GreenPass.servizio = 2;
    }
    else
    {
        printf("%s non è valido", argv[3]);
        exit(1);
    }

    sockFD = Socket(AF_INET, SOCK_STREAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_port  = htons(1026);

    if(inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <0)
    {
        fprintf(stderr, "Errore inet_pton per %s\n", argv[1]);
        exit(1);
    }

    Connect(sockFD, (struct sockaddr *)&servaddr, sizeof(servaddr));

    //Scrivo Green Pass e la richiesta del serverG
    if(write(sockFD, &GreenPass, sizeof(GreenPass)) != sizeof(GreenPass))
    {
        perror("Errore write");
        exit(1);
    }

    printf("Richiesta Inoltrata\n");

    //Lettura del green pass richiesto a serverG

    close(sockFD);
    exit(0);
}
