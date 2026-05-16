#include "../include/server.h"

int *connexions_actives;

/*
 Objectif : éviter zombies
*/
void handle_sigchld(int sig)
{
    (void)sig;

    while (waitpid(-1,
                   NULL,
                   WNOHANG) > 0)
    {
        (*connexions_actives)--;
    }
}

int main(void)
{
    int listenfd, connfd;
    struct sockaddr_in srv;

    int client_number = 0;

    // mémoire partagée
    connexions_actives =
        mmap(NULL,
             sizeof(int),
             PROT_READ | PROT_WRITE,
             MAP_SHARED | MAP_ANONYMOUS,
             -1,
             0);

    *connexions_actives = 0;

    signal(SIGCHLD,
           handle_sigchld);

    // socket
    listenfd = socket(AF_INET,
                      SOCK_STREAM,
                      0);

    if (listenfd < 0)
    {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int opt = 1;

    setsockopt(listenfd,
               SOL_SOCKET,
               SO_REUSEADDR,
               &opt,
               sizeof(opt));

    memset(&srv,
           0,
           sizeof(srv));

    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = INADDR_ANY;
    srv.sin_port = htons(PORT);

    // bind
    if (bind(listenfd,
             (struct sockaddr *)&srv,
             sizeof(srv)) < 0)
    {
        perror("bind");
        exit(EXIT_FAILURE);
    }

    // listen
    if (listen(listenfd,
               BACKLOG) < 0)
    {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("Serveur fork démarré sur port %d\n",
           PORT);

    while (1)
    {
        connfd =
            accept(listenfd,
                   NULL,
                   NULL);

        if (connfd < 0)
        {
            perror("accept");
            continue;
        }

        client_number++;

        pid_t pid = fork();

        if (pid < 0)
        {
            perror("fork");
            close(connfd);
            continue;
        }

        // fils
        if (pid == 0)
        {
            close(listenfd);

            handle_client(connfd,
                           client_number);

            exit(0);
        }

        // père
        (*connexions_actives)++;

        printf("Connexions actives : %d\n",
               *connexions_actives);

        close(connfd);
    }

    close(listenfd);

    return 0;
}