#ifndef TCP_SCAN_H
#define TCP_SCAN_H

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

#define MAX_THREADS 100  // Nombre maximal de threads simultanés
#define TIMEOUT 1        // Timeout en secondes

// Structure pour stocker les arguments du scan
typedef struct {
    const char *ip;
    int port;
} ScanArgs;

// Déclaration de la fonction de scan
void *scan_port(void *arg);

#endif // TCP_SCAN_H
