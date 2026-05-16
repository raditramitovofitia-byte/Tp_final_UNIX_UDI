#include "../include/server.h"
#include <syslog.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#define PIDFILE "/tmp/myserverd.pid"

void daemonize()
{
    pid_t pid;

    // 1er fork
    pid = fork();
    if (pid < 0)
        exit(EXIT_FAILURE);
    if (pid > 0)
        exit(EXIT_SUCCESS);

    // nouvelle session
    if (setsid() < 0)
        exit(EXIT_FAILURE);

    // 2e fork
    pid = fork();
    if (pid < 0)
        exit(EXIT_FAILURE);
    if (pid > 0)
        exit(EXIT_SUCCESS);

    // environnement propre
    chdir("/");
    umask(0);

    // fermeture fd
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);

    open("/dev/null", O_RDONLY);
    open("/dev/null", O_WRONLY);
    open("/dev/null", O_WRONLY);

    // PID FILE (SAFE)
    FILE *f = fopen(PIDFILE, "w");
    if (f == NULL)
    {
        // syslog pas encore ouvert ici → rien
        return;
    }

    fprintf(f, "%d\n", getpid());
    fclose(f);
}

void remove_pidfile()
{
    unlink(PIDFILE);
}

int main()
{
    int listenfd, connfd;
    struct sockaddr_in srv;
    socklen_t len = sizeof(srv);

    // daemon init
    daemonize();

    openlog("myserverd", LOG_PID | LOG_CONS, LOG_DAEMON);

    syslog(LOG_INFO, "Daemon started");

    // socket
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenfd < 0)
    {
        syslog(LOG_ERR, "socket failed");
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
        syslog(LOG_ERR, "bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(listenfd, BACKLOG) < 0)
    {
        syslog(LOG_ERR, "listen failed");
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        connfd = accept(listenfd, (struct sockaddr*)&srv, &len);

        if (connfd < 0)
        {
            syslog(LOG_WARNING, "accept error");
            continue;
        }

        syslog(LOG_INFO, "client connected fd=%d", connfd);

        char buffer[BUFFER_SIZE];
        int n;

        while ((n = read(connfd, buffer, sizeof(buffer) - 1)) > 0)
        {
            buffer[n] = '\0';

            char response[1200];
            snprintf(response, sizeof(response),
                     "Echo daemon : %s", buffer);

            write(connfd, response, strlen(response));
        }

        syslog(LOG_WARNING, "client disconnected fd=%d", connfd);

        close(connfd);
    }

    close(listenfd);
    closelog();
    remove_pidfile();

    return 0;
}