#include "../include/server.h"

/*
 Objectif : gérer un client connecté
 Paramètres :
 - connfd : socket client
 - client_id : numéro client
 Retour : aucun
*/

void handle_client(int connfd, int client_id)
{
    char buffer[BUFFER_SIZE];

    while (1)
    {
        memset(buffer, 0, BUFFER_SIZE);

        int n = read(connfd,
                     buffer,
                     BUFFER_SIZE - 1);

        if (n < 0)
        {
            perror("read");
            continue;
        }

        if (n == 0)
        {
            break;
        }

        buffer[n] = '\0';

        char response[1200];

        snprintf(response,
                 sizeof(response),
                 "[Connexion #%d] Echo : %s",
                 client_id,
                 buffer);

        if (write(connfd,
                  response,
                  strlen(response)) < 0)
        {
            perror("write");
        }
    }

    close(connfd);
}
