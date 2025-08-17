#include "TCP.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>
#include <sys/select.h>

#define MAX_THREADS 100
#define TIMEOUT 1

typedef struct {
    const char *ip;
    int port;
} ScanArgs;

void *scan_port(void *arg) {
    ScanArgs *args = (ScanArgs *)arg;
    int sock;
    struct sockaddr_in target;

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        free(args);
        pthread_exit(NULL);
    }

    target.sin_family = AF_INET;
    target.sin_port = htons(args->port);
    inet_pton(AF_INET, args->ip, &target.sin_addr);

    int flags = fcntl(sock, F_GETFL, 0);
    if (flags < 0 || fcntl(sock, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("fcntl");
        close(sock);
        free(args);
        pthread_exit(NULL);
    }

    int ret = connect(sock, (struct sockaddr *)&target, sizeof(target));
    if (ret < 0 && errno != EINPROGRESS) {
        printf("[-] Port %d fermé (connexion échouée)\n", args->port);
        close(sock);
        free(args);
        pthread_exit(NULL);
    }

    fd_set fdset;
    FD_ZERO(&fdset);
    FD_SET(sock, &fdset);
    struct timeval tv = { .tv_sec = TIMEOUT, .tv_usec = 0 };

    ret = select(sock + 1, NULL, &fdset, NULL, &tv);
    if (ret > 0 && FD_ISSET(sock, &fdset)) {
        int so_error;
        socklen_t len = sizeof(so_error);
        getsockopt(sock, SOL_SOCKET, SO_ERROR, &so_error, &len);
        if (so_error == 0)
            printf("[+] Port %d ouvert\n", args->port);
        else
            printf("[-] Port %d fermé\n", args->port);
    } else if (ret == 0) {
        printf("[-] Port %d fermé (timeout)\n", args->port);
    } else {
        printf("[-] Port %d fermé (erreur select)\n", args->port);
    }

    close(sock);
    free(args);
    pthread_exit(NULL);
}

void scan_tcp(const char *ip, int start_port, int end_port) {
    pthread_t threads[MAX_THREADS];
    int thread_count = 0;

    for (int port = start_port; port <= end_port; port++) {
        if (thread_count >= MAX_THREADS) {
            for (int i = 0; i < thread_count; i++)
                pthread_join(threads[i], NULL);
            thread_count = 0;
        }

        ScanArgs *args = malloc(sizeof(ScanArgs));
        if (!args) {
            perror("malloc");
            continue;
        }

        args->ip = ip;
        args->port = port;
        pthread_create(&threads[thread_count], NULL, scan_port, args);
        thread_count++;
    }

    for (int i = 0; i < thread_count; i++)
        pthread_join(threads[i], NULL);
}
