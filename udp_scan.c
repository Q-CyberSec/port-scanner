#include "udp_scan.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/time.h>
#include <sys/select.h>
#include <string.h>

#define UDP_TIMEOUT 1  // Timeout en secondes

void udp_scan_port(const char *ip, int port) {
    int sock;
    struct sockaddr_in target;
    char buffer[1] = "A";  // Message minimal

    // Création du socket UDP
    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Erreur socket UDP");
        return;
    }

    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    inet_pton(AF_INET, ip, &target.sin_addr);

    // Passage du socket en mode non bloquant
    int flags = fcntl(sock, F_GETFL, 0);
    if (flags < 0) {
        perror("Erreur fcntl F_GETFL");
        close(sock);
        return;
    }
    if (fcntl(sock, F_SETFL, flags | O_NONBLOCK) < 0) {
        perror("Erreur fcntl F_SETFL");
        close(sock);
        return;
    }

    // Envoi d'un paquet UDP
    if (sendto(sock, buffer, sizeof(buffer), 0, (struct sockaddr *)&target, sizeof(target)) < 0) {
        perror("Erreur sendto");
        close(sock);
        return;
    }

    // Attente de réponse avec select()
    fd_set fdset;
    FD_ZERO(&fdset);
    FD_SET(sock, &fdset);
    struct timeval tv = { UDP_TIMEOUT, 0 };

    int ret = select(sock + 1, &fdset, NULL, NULL, &tv);
    if (ret > 0 && FD_ISSET(sock, &fdset)) {
        // Une réponse a été reçue : on considère que le port est fermé (ou bien qu'il a renvoyé une réponse)
        printf("[-] UDP Port %d fermé (réponse reçue)\n", port);
    } else if (ret == 0) {
        // Pas de réponse, le port est peut-être ouvert ou filtré
        printf("[+] UDP Port %d ouvert|filtré (pas de réponse)\n", port);
    } else {
        printf("[-] UDP Port %d fermé (select error)\n", port);
    }

    close(sock);
}
