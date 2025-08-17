#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>  // pour dup et close
#include <fcntl.h>   // pour open()
#include "TCP.h"

int parse_ports(const char *port_arg, int *start, int *end) {
    if (strchr(port_arg, '-')) {
        sscanf(port_arg, "%d-%d", start, end);
        if (*start > *end || *start < 1 || *end > 65535) return 0;
    } else {
        *start = *end = atoi(port_arg);
        if (*start < 1 || *start > 65535) return 0;
    }
    return 1;
}

int main(int argc, char *argv[]) {
    const char *ip = NULL;
    const char *port_arg = NULL;
    const char *output_file = NULL;

    // Analyse manuelle des arguments
    for (int i = 1; i < argc; i++) {
        if (!ip && argv[i][0] != '-') {
            ip = argv[i];
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            port_arg = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output_file = argv[++i];
        } else {
            fprintf(stderr, "Argument inconnu ou mal placé : %s\n", argv[i]);
            return 1;
        }
    }

    if (!ip || !port_arg) {
        fprintf(stderr, "Utilisation : %s <IP> -p <port|port-debut-port-fin> [-o fichier.txt]\n", argv[0]);
        return 1;
    }

    int start_port, end_port;
    if (!parse_ports(port_arg, &start_port, &end_port)) {
        fprintf(stderr, "Plage de ports invalide.\n");
        return 1;
    }

    // Gestion de l'option -o
    FILE *out = NULL;
    int backup_stdout = -1;
    if (output_file != NULL) {
        out = fopen(output_file, "w");
        if (!out) {
            perror("Erreur ouverture fichier sortie");
            return 1;
        }
        backup_stdout = dup(fileno(stdout));
        dup2(fileno(out), fileno(stdout));
    }

    printf("[*] Scan TCP de %s ports %d à %d\n", ip, start_port, end_port);
    scan_tcp(ip, start_port, end_port);

    // Restauration stdout si redirigé
    if (output_file != NULL) {
        fflush(stdout);
        dup2(backup_stdout, fileno(stdout));
        close(backup_stdout);
        fclose(out);
        printf("Résultats enregistrés dans %s\n", output_file);
    }

    return 0;
}
