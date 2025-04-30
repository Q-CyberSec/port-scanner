#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>
#include <sys/select.h>

#define MAX_THREADS 100  // Limite le nombre de threads simultanés
#define TIMEOUT 1        // Timeout en secondes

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
        perror("Erreur socket");
        free(args);
        pthread_exit(NULL);
    }

    target.sin_family = AF_INET;
    target.sin_port = htons(args->port);
    inet_pton(AF_INET, args->ip, &target.sin_addr);

    // Passe le socket en mode non bloquant
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags < 0) {
        perror("Erreur fcntl F_GETFL");
        close(sock);
        free(args);
        pthread_exit(NULL);
    }
    if (fcntl(sock, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("Erreur fcntl F_SETFL");
        close(sock);
        free(args);
        pthread_exit(NULL);
    }

    int ret = connect(sock, (struct sockaddr *)&target, sizeof(target));
    if (ret < 0) {
        if (errno != EINPROGRESS) {
            // Échec immédiat de la connexion
            printf("[-] Port %d fermé (connexion impossible)\n", args->port);
            close(sock);
            free(args);
            pthread_exit(NULL);
        }
    }

    // Utilisation de select() pour attendre la fin de la connexion
    fd_set fdset;
    FD_ZERO(&fdset);
    FD_SET(sock, &fdset);
    struct timeval tv;
    tv.tv_sec = TIMEOUT;
    tv.tv_usec = 0;

    ret = select(sock + 1, NULL, &fdset, NULL, &tv);
    if (ret > 0 && FD_ISSET(sock, &fdset)) {
        int so_error;
        socklen_t len = sizeof(so_error);
        getsockopt(sock, SOL_SOCKET, SO_ERROR, &so_error, &len);
        if (so_error == 0) {
            printf("[+] Port %d ouvert\n", args->port);
        } else {
            printf("[-] Port %d fermé\n", args->port);
        }
    } else if (ret == 0) {
        // Timeout
        printf("[-] Port %d fermé (timeout)\n", args->port);
    } else {
        // Erreur avec select()
        printf("[-] Port %d fermé (select error)\n", args->port);
    }

    close(sock);
    free(args);
    pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
    if (argc != 3 && argc != 4) {
        printf("Utilisation : %s <IP> <Port unique> ou %s <IP> <Port début> <Port fin>\n", argv[0], argv[0]);
        return 1;
    }

    const char *ip = argv[1];
    pthread_t threads[MAX_THREADS];
    int thread_count = 0;

    if (argc == 3) {
        // Scan d'un seul port
        ScanArgs *args = malloc(sizeof(ScanArgs));
        args->ip = ip;
        args->port = atoi(argv[2]);
        pthread_create(&threads[0], NULL, scan_port, args);
        pthread_join(threads[0], NULL);
    } else {
        // Scan d'une plage de ports
        int start_port = atoi(argv[2]);
        int end_port = atoi(argv[3]);

        for (int port = start_port; port <= end_port; port++) {
            if (thread_count >= MAX_THREADS) {
                for (int i = 0; i < thread_count; i++) {
                    pthread_join(threads[i], NULL);
                }
                thread_count = 0;
            }
            ScanArgs *args = malloc(sizeof(ScanArgs));
            args->ip = ip;
            args->port = port;
            pthread_create(&threads[thread_count], NULL, scan_port, args);
            thread_count++;
        }
        // Attendre que tous les threads se terminent
        for (int i = 0; i < thread_count; i++) {
            pthread_join(threads[i], NULL);
        }
    }

    return 0;
}
