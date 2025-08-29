#include "dns/posix.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {
    printf("Testing POSIX getaddrinfo function\n");
    printf("===================================\n\n");
    
    // Initialize the resolver
    if (dns_resolver_init() != 0) {
        fprintf(stderr, "Failed to initialize DNS resolver\n");
        return 1;
    }
    
    struct addrinfo hints = {0};
    hints.ai_family = AF_INET;  // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    
    struct addrinfo* result = NULL;
    
    const char* hostname = "github.com";
    printf("Resolving %s using getaddrinfo...\n", hostname);
    
    int status = dns_resolver_getaddrinfo(hostname, NULL, &hints, &result);
    
    if (status != 0) {
        printf("getaddrinfo failed with error code: %d\n", status);
        dns_resolver_cleanup();
        return 1;
    }
    
    printf("Success! Found addresses:\n");
    
    int count = 0;
    struct addrinfo* current = result;
    while (current != NULL) {
        if (current->ai_family == AF_INET) {
            struct sockaddr_in* sin = (struct sockaddr_in*)current->ai_addr;
            char ip_str[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &sin->sin_addr, ip_str, INET_ADDRSTRLEN);
            printf("  %d: %s (family=%d, socktype=%d, protocol=%d)\n",
                   ++count, ip_str, current->ai_family, current->ai_socktype, current->ai_protocol);
        }
        current = current->ai_next;
    }
    
    printf("Total addresses: %d\n", count);
    
    // Free the results
    dns_resolver_freeaddrinfo(result);
    dns_resolver_cleanup();
    
    return 0;
}
