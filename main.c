#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tcp_scan.h"
#include "udp_scan.h"

void print_usage(const char *prog) {
    printf("Utilisation : %s <IP> <tcp|udp> <Port unique> ou %s <IP> <tcp|udp> <Port début> <Port fin>\n", prog, prog);
}

int main(int argc, char *argv[]) {
    if (argc != 4 && argc != 5) {
         print_usage(argv[0]);
         return 1;
    }
    
    const char *ip = argv[1];
    const char *protocol = argv[2];

    if (argc == 4) {
         // Scan d'un seul port
         int port = atoi(argv[3]);
         if (strcmp(protocol, "tcp") == 0) {
              tcp_scan_port(ip, port);
         } else if (strcmp(protocol, "udp") == 0) {
              udp_scan_port(ip, port);
         } else {
              print_usage(argv[0]);
         }
    } else {  // argc == 5
         int start_port = atoi(argv[3]);
         int end_port = atoi(argv[4]);
         for (int port = start_port; port <= end_port; port++) {
              if (strcmp(protocol, "tcp") == 0) {
                   tcp_scan_port(ip, port);
              } else if (strcmp(protocol, "udp") == 0) {
                   udp_scan_port(ip, port);
              } else {
                   print_usage(argv[0]);
                   return 1;
              }
         }
    }
    
    return 0;
}