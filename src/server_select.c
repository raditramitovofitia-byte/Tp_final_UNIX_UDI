#include "../include/server.h"
#include <sys/select.h>
#include <arpa/inet.h>

int main()
{
    int listenfd, connfd, maxfd;
    int clients[FD_SETSIZE];
    int i;

    struct sockaddr_in srv;
    socklen_t len = sizeof(srv);

    fd_set readfds, tmpfds;

    char buffer[BUFFER_SIZE];

    // init clients
    for (i = 0; i < FD_SETSIZE; i++)
        clients[i] = -1;

    // socket
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&srv, 0, sizeof(srv));
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = INADDR_ANY;
    srv.sin_port = htons(PORT);

    if (bind(listenfd, (struct sockaddr*)&srv, sizeof(srv)) < 0)
    {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    if (listen(listenfd, BACKLOG) < 0)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Serveur SELECT démarré sur port %d\n", PORT);

    FD_ZERO(&readfds);
    FD_SET(listenfd, &readfds);
    maxfd = listenfd;

    while (1)
    {
        tmpfds = readfds;

        if (select(maxfd + 1, &tmpfds, NULL, NULL, NULL) < 0)
        {
            perror("select");
            continue;
        }

        // NEW CONNECTION
        if (FD_ISSET(listenfd, &tmpfds))
        {
            connfd = accept(listenfd, (struct sockaddr*)&srv, &len);

            if (connfd < 0)
            {
                perror("accept");
                continue;
            }

            printf("Nouveau client connecté: fd=%d\n", connfd);

            for (i = 0; i < FD_SETSIZE; i++)
            {
                if (clients[i] == -1)
                {
                    clients[i] = connfd;
                    FD_SET(connfd, &readfds);

                    if (connfd > maxfd)
                        maxfd = connfd;

                    break;
                }
            }
        }

        // CLIENTS DATA
        for (i = 0; i < FD_SETSIZE; i++)
        {
            int sd = clients[i];

            if (sd > 0 && FD_ISSET(sd, &tmpfds))
            {
                memset(buffer, 0, sizeof(buffer));

                int n = read(sd, buffer, sizeof(buffer) - 1);

                if (n <= 0)
                {
                    printf("Client déconnecté fd=%d\n", sd);

                    close(sd);
                    FD_CLR(sd, &readfds);
                    clients[i] = -1;
                }
                else
                {
                    buffer[n] = '\0';

                    char response[BUFFER_SIZE];

                    snprintf(response, sizeof(response),
                    "Echo select : %.900s", buffer);

                    write(sd, response, strlen(response));

                    printf("Reçu: %s", buffer);
                }
            }
        }
    }

    close(listenfd);
    return 0;
}