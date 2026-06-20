//centroVaccinale.c
#include <stdio.h>
#include <sys/types.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <time.h>
#include "wrapper.h"

#define SCAD_6_MESI 15778800

struct green_pass
{
    char cf[11];
    time_t scadenza;
    int servizio;
};

int main(int argc, char **argv)
{
    int listenFD, connFD, serverVFD;
    int n;
    struct sockaddr_in servaddr;
    struct sockaddr_in serverV;
    struct green_pass GreenPass;
    pid_t pid;
    int logging=1;
    int n_client=0;

    if(argc != 2)
    {
        fprintf(stderr, "usage: %s <IPaddress>\n", argv[0]);
        exit(1);
    }

    listenFD = Socket(AF_INET, SOCK_STREAM, 0);

    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(1024);
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);

    Bind(listenFD, (struct sockaddr *)&servaddr, sizeof(servaddr));

    Listen(listenFD, 1024);

    for( ; ; )
    {
        connFD = Accept(listenFD, (struct sockaddr *)NULL, NULL);
        n_client++;

        if((pid = fork()) <0)
        {
            perror("Errore fork\n");
            exit(1);
        }

        if(pid == 0)
        {
            close(listenFD);

            while((n = read(connFD, GreenPass.cf, 10)) >0)
            {
                GreenPass.cf[n] = 0;

                if(fputs(GreenPass.cf, stdout) == EOF)
                {
                    fprintf(stderr, "Errore fputs\n");
                    exit(1);
                }

                GreenPass.scadenza = time(NULL) + SCAD_6_MESI;
                GreenPass.servizio = -1;

                if(n<0)
                {
                    fprintf(stderr, "Errore read\n");
                    exit(1);
                }

                //invia i dati al serverV
                serverVFD = Socket(AF_INET, SOCK_STREAM, 0);

                serverV.sin_family = AF_INET;
                serverV.sin_port = htons(1025);

                if(inet_pton(AF_INET, argv[1], &serverV.sin_addr) <0)
                {
                    fprintf(stderr, "Errore inet_pton per %s\n", argv[1]);
                    exit(1);
                }

                Connect(serverVFD, (struct sockaddr *)&serverV, sizeof(serverV));

                if(write(serverVFD, &GreenPass, sizeof(GreenPass)) != sizeof(GreenPass))
                {
                    perror("Errore write\n");
                    exit(1);
                }

                printf("Green Pass inoltrato al serverV\n");

                close(serverVFD);

                close(connFD);
                exit(0);
            }

            exit(0);
        }
        else
        {
            close(connFD);
        }
    }
}
