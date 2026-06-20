//serverV.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <string.h>
#include <time.h>
#include <semaphore.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "wrapper.h"

#define SCAD_6_MESI 15778800
#define SCAD_2_GIORNI 172800

struct green_pass
{
    char cf[11];
    time_t scadenza;
    int servizio;
};

int main(int argc, char **argv)
{
    int listFD, connFD;
    struct sockaddr_in serv_add;
    struct green_pass received;
    struct green_pass temp;
    pid_t pid;
    int zero = 0;
    int i=0;
    FILE *file = fopen("file", "rb+");
    sem_t* access = sem_open("semaphore",O_CREAT,O_RDWR,1);

    listFD = Socket(AF_INET, SOCK_STREAM, 0);

    serv_add.sin_family = AF_INET;
    serv_add.sin_port = htons(1025);
    serv_add.sin_addr.s_addr = htonl(INADDR_ANY),

    Bind(listFD, (struct sockaddr *)&serv_add, sizeof(serv_add));

    Listen(listFD, 1025);

    while(1)
    {
        connFD = Accept(listFD, (struct sockaddr *)NULL, NULL);

        if((pid = fork()) <0)
        {
            perror("Errore fork\n");
            exit(1);s
        }

        if(pid == 0)
        {
            close(listFD);

            if(read(connFD, &received, sizeof(received)) != sizeof(received))
            {
                perror("Errore read!\n");
                exit(1);
            }

            switch(received.servizio)
            {
                case -1:
                //Caso in cui il servizio richiesto arrivi dal centro vaccinale, richiede l'inserimento del green pass
                //Bisogna controllare che non esista già un green pass associato alla tessera dell'utente
                fseek(file,0,SEEK_SET);

                while(fread(&temp, sizeof(struct green_pass), 1, file) == 1)
                {
                    if(strcmp(temp.cf, received.cf) == 0)
                    {
                        fseek(file, -(sizeof(struct green_pass)), SEEK_CUR);
                        sem_wait(access);
                        fwrite(&received, sizeof(struct green_pass), 1, file);
                        sem_post(access);
                        printf("Tessera sanitaria: %s aggiornata\n", received.cf);
                        printf("Scadenza: %.24s\r\n", ctime(&received.scadenza));
                        printf("-----\n");
                        close(connFD);
                        exit(0);
                        break;
                    }
                }

                sem_post(access);

                //Nel caso in cui risulti essere un nuovo green pass
                fseek(file, 0, SEEK_END);
                sem_wait(access);
                fwrite(&received, sizeof(struct green_pass), 1, file);
                sem_post(access);

                printf("Tessera sanitaria: %s\n", received.cf);
                printf("Scadenza: %.24s\r\n", ctime(&received.scadenza));
                printf("-----\n");s

                close(connFD);
                exit(0);
                break;

                case 0:
                //richiesta in arrivo da clientS tramite serverG, restituire green pass associato alla tessera inviata
                fseek(file, 0, SEEK_SET);

                while(fread(&temp, sizeof(struct green_pass), 1, file) == 1)
                {
                    if(strcmp(temp.cf, received.cf) == 0)
                    {
                        sem_wait(access);
                        if(write(connFD, &temp, sizeof(struct green_pass)) != sizeof(struct green_pass))
                        {
                            sem_post(access);
                            perror("Errore write\n");
                            exit(1);
                        }
                        else
                        {
                            sem_post(access);
                            close(connFD);
                            exit(0);
                        }
                    }
                }

                //Nel caso in cui non ci sia il green pass invio 0 a serverG
                if(write(connFD, &zero, sizeof(int)) != sizeof(int))
                {
                    perror("Errore write\n");
                    exit(1);
                }

                close(connFD);
                exit(0);

                break;

                case 1:
                //Servizio richiesto da clientT (convalida) tramite serverG
                i=0;
                printf("Convalida greenPass in corso\n");

                fseek(file, 0, SEEK_SET);

                while(fread(&temp, sizeof(struct green_pass), 1, file) == 1)
                {
                    if(strcmp(temp.cf, received.cf) == 0)
                    {
                        if(temp.servizio == 3) //Nel caso in cui sia stato agggiunto come greenPass da tampone in precedenza
                        {
                            temp.scadenza = time(NULL) + SCAD_2_GIORNI;
                        }
                        else
                        {
                            temp.scadenza = time(NULL) + SCAD_6_MESI;
                        }

                        printf("Green Pass convalidato\n");
                        fseek(file, i*sizeof(struct green_pass), SEEK_SET);
                        sem_wait(access);
                        fwrite(&temp, sizeof(struct green_pass), 1, file);
                        sem_post(access);
                        close(connFD);
                        exit(0);
                    }
                    else
                    {
                        i++;
                    }
                }

                sem_post(access);

                //Nel caso non sia nel file dei vaccinati, ottiene green pass valido 2 giorni, avendo fatto il tampone
                strcpy(temp.cf, received.cf);
                temp.scadenza = time(NULL) + SCAD_2_GIORNI;
                temp.servizio = 3;
                printf("Tessera Sanitaria: %s\n", temp.cf);
                printf("Scadenza: %.24s\r\n", ctime(&temp.scadenza));
                sem_wait(access);
                fseek(file, 0, SEEK_END);
                fwrite(&temp, sizeof(struct green_pass), 1, file);
                sem_post(access);

                close(connFD);
                exit(0);
                break;

                case 2:

                printf("Invalidamento green pass in corso\n");
                i=0;
                fseek(file, 0, SEEK_SET);

                while(fread(&temp, sizeof(struct green_pass), 1, file) == 1)
                {
                    if(strcmp(temp.cf, received.cf) == 0)
                    {
                        temp.scadenza = time(NULL) - SCAD_2_GIORNI;
                        printf("Green Pass invalidato\n");
                        fseek(file, i*sizeof(struct green_pass), SEEK_SET);
                        sem_wait(access);
                        fwrite(&temp, sizeof(struct green_pass), 1, file);
                        sem_post(access);
                        close(connFD);
                        exit(0);
                    }
                    else
                    {
                        i++;
                    }
                }

                sem_post(access);

                //Nel caso non sia presente nei vaccinati, lo inserisco ugualmente poichè dopo la guarigione avrà il green pass
                strcpy(temp.cf, received.cf);
                temp.scadenza = time(NULL) - SCAD_2_GIORNI;
                printf("Tessera Sanitaria: %s\n", temp.cf);
                printf("Scadenza: %.24s\r\n", ctime(&temp.scadenza));
                sem_wait(access);
                fseek(file ,0, SEEK_END);
                fwrite(&temp, sizeof(struct green_pass), 1, file);
                sem_post(access);

                break;
            }

            fclose(file);
            sem_unlink("semaphore");
            close(connFD);
            exit(0);
        }
        else
        {
            close(connFD);
        }
    }

    exit(0);
}
