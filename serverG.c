//serverG.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include<errno.h>
#include<netdb.h>
#include "wrapper.h"
#include <time.h>



struct green_pass {
  char cf[21];
  time_t scadenza;
  int servizio;
};

int main(int argc,char **argv)
{
    int sockFD; //Descrittore per connettersi a clientS
    int listenFD; //Descrittore per ascoltare nuobve connessioni da clientS o clientT
    int n;
    int requestFD; //Descrittore per scrivere a serverV
    struct green_pass GreenPass;
    struct sockaddr_in servaddr; //porta per i clientT
    struct sockaddr_in requestaddr; //porta per serverV
    pid_t pid;

    if(argc != 2)
    {
        fprintf(stderr, "usage: %s <IPaddress>\n", argv[0]);
        exit(1);
    }

    //Comportamento del server

    listenFD = Socket(AF_INET, SOCK_STREAM, 0);
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(1026);
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);

    Bind(listenFD, (struct sockaddr *)&servaddr, sizeof(servaddr));

    Listen(listenFD, 1026);

    for( ; ; )
    {
        sockFD = Accept(listenFD, (struct sockaddr *)NULL, NULL);

        if((pid = fork()) <0)
        {
            perror("Errore con fork\n");
            exit(1);
        }

        if(pid == 0)
        {
            close(listenFD);

            //Riceve green pass e richiesta servizio dal client
            while((n = read(sockFD, &GreenPass, sizeof(GreenPass))) >0)
            {
                GreenPass.cf[11] = 0;

                printf("Tessera Sanitaria: %s\n", GreenPass.cf);

                if(n<0)
                {
                    fprintf(stderr, "Errore read\n");
                    exit(1);
                }

                //Comportamento client
                requestFD = Socket(AF_INET, SOCK_STREAM, 0);
                requestaddr.sin_family = AF_INET;
                requestaddr.sin_port = htons(1025);

                if(inet_pton(AF_INET, argv[1], &requestaddr.sin_addr) <0)
                {
                    fprintf(stderr, "errore inet_pton per %s\n", argv[1]);
                    exit(1);
                }

                //Connessione a serverV
                Connect(requestFD, (struct sockaddr *)&requestaddr, sizeof(requestaddr));
                //scrivo su serverV
                if(write(requestFD, &GreenPass, sizeof(GreenPass)) != sizeof(GreenPass))
                {
                    perror("Errore write\n");
                    exit(1);
                }

                printf("Richiesta inoltrata\n");
                printf("Servizio: %d\n", GreenPass.servizio);

                //Se il servizio è quello di clientS
                if(GreenPass.servizio == 0)
                {
                    int r = read(requestFD, &GreenPass, sizeof(GreenPass));

                    if((r != sizeof(GreenPass)) && (r != sizeof(int)))
                    {
                        perror("Errore read\n");
                        exit(1);
                    }
                    else if(r < sizeof(GreenPass))
                    {
                        printf("Green Pass non trovato!!!\n");
                    }
                    else
                    {
                        printf("Tessera Sanitaria: %s\n", GreenPass.cf);
                        printf("Scadenza: %.24s\r\n", ctime(&GreenPass.scadenza));
                        //Scrivo GreenPass a clientS
                        if(write(sockFD, &GreenPass, sizeof(GreenPass)) < sizeof(GreenPass))
                        {
                            perror("Errore write\n");
                            exit(1);
                        }
                    }

                    close(sockFD);
                    close(requestFD);
                    exit(0);

                    } //Se il servizio richiesto è quello o uno di quelli di clientT
                    else if(GreenPass.servizio == 1 || GreenPass.servizio == 2)
                    {
                        close(sockFD);
                        close(requestFD);
                        exit(0);
                    }
                }
            }
        }

        close(sockFD);
        exit(0);
}
