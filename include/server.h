#ifndef SERVER_H
#define SERVER_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <fcntl.h>

#define PORT 9999
#define BACKLOG 10
#define BUFFER_SIZE 1024

void handle_client(int connfd, int client_id);
void handle_sigchld(int sig);

#endif
