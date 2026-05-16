#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>

#define PORT 9999
#define BACKLOG 10
#define BUFFER_SIZE 1024

void handle_sigchld(int sig) {
    (void)sig;

    while (waitpid(-1, NULL, WNOHANG) > 0);
}

int main() {

    int listenfd, connfd;
    struct sockaddr_in servaddr, cliaddr;
    socklen_t len;

    char buffer[BUFFER_SIZE];
    int client_number = 0;

    signal(SIGCHLD, handle_sigchld);

    // Création socket
    listenfd = socket(AF_INET, SOCK_STREAM, 0);

    if (listenfd < 0) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    int opt = 1;

    setsockopt(listenfd,
               SOL_SOCKET,
               SO_REUSEADDR,
               &opt,
               sizeof(opt));

    memset(&servaddr, 0, sizeof(servaddr));

    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    // Bind
    if (bind(listenfd,
             (struct sockaddr *)&servaddr,
             sizeof(servaddr)) < 0) {

        perror("bind");
        close(listenfd);
        exit(EXIT_FAILURE);
    }

    // Listen
    if (listen(listenfd, BACKLOG) < 0) {
        perror("listen");
        close(listenfd);
        exit(EXIT_FAILURE);
    }

    printf("Serveur concurrent démarré sur le port %d...\n", PORT);

    while (1) {

        len = sizeof(cliaddr);

        connfd = accept(listenfd,
                        (struct sockaddr *)&cliaddr,
                        &len);

        if (connfd < 0) {
            perror("accept");
            continue;
        }

        client_number++;

        pid_t pid = fork();

        if (pid < 0) {

            perror("fork");
            close(connfd);
            continue;
        }

        // Processus enfant
        if (pid == 0) {

            close(listenfd);

            printf("Client #%d connecté (PID=%d)\n",
                   client_number,
                   getpid());

            while (1) {

                memset(buffer, 0, BUFFER_SIZE);

                int n = read(connfd,
                             buffer,
                             BUFFER_SIZE - 1);

                if (n <= 0) {
                    break;
                }

                buffer[n] = '\0';

                printf("[PID %d] Message : %s\n",
                       getpid(),
                       buffer);

                char response[1200];

                snprintf(response,
                         sizeof(response),
                         "[PID %d] Echo : %s",
                         getpid(),
                         buffer);

                write(connfd,
                      response,
                      strlen(response));
            }

            printf("Client déconnecté (PID=%d)\n",
                   getpid());

            close(connfd);

            exit(0);
        }

        // Processus parent
        close(connfd);
    }

    close(listenfd);

    return 0;
}