//clientS.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <time.h>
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
    struct sockaddr_in servaddr;
    struct green_pass GreenPass;

    if(argc != 3)
    {
        fprintf(stderr, "Usage: %s <IPaddress> <TesseraSanitaria>\n", argv[0]);
        exit(1);
    }

    if(strlen(argv[2]) != 20)
    {
        fprintf(stderr, "Tessera Sanitaria non valida\n");
        exit(1);
    }

    //Preparazione green pass
    strcpy(GreenPass.cf, argv[2]);
    GreenPass.servizio = 0;

    sockFD = Socket(AF_INET, SOCK_STREAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(1026);

    if(inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <0)
    {
        fprintf(stderr, "Errore inet_pton %s\n", argv[1]);
        exit(1);
    }

    Connect(sockFD, (struct sockaddr *)&servaddr, sizeof(servaddr));
    //Scrivo green pass e la richiesta del serverG
    if(write(sockFD, &GreenPass, sizeof(GreenPass)) != sizeof(GreenPass))
    {
        perror("Errore write\n");
        exit(1);
    }

    printf("Richiesta Inoltrata\n");

    //Lettura del green pass richiesto da serverG
    if(read(sockFD, &GreenPass, sizeof(GreenPass)) != sizeof(GreenPass))
    {
        perror("Errore read\n");
        exit(1);
    }

    printf("Tessera Sanitaria: %s\n", GreenPass.cf);
    printf("Scadenza: %.24s\r\n", ctime(&GreenPass.scadenza));

    if(GreenPass.scadenza >= time(NULL))
    {
        printf("Stato Green Pass: VALIDO\n");
    }
    else
    {
        printf("Stato Green Pass: NON VALIDO\n");
    }
    close(sockFD);
    exit(0);
}
