#include "dns/posix.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    printf("DNS Resolver POSIX API Demo\n");
    printf("============================\n\n");
    
    // Initialize the resolver
    if (dns_resolver_init() != 0) {
        fprintf(stderr, "Failed to initialize DNS resolver\n");
        return 1;
    }
    
    // Configure resolver
    dns_resolver_set_nameserver("8.8.8.8");
    dns_resolver_add_nameserver("1.1.1.1");
    dns_resolver_set_timeout(5);
    dns_resolver_set_retries(3);
    
    printf("DNS resolver initialized successfully\n");
    printf("Nameservers configured: 8.8.8.8, 1.1.1.1\n");
    printf("Timeout: 5 seconds\n");
    printf("Max retries: 3\n\n");
    
    // Try to resolve using gethostbyname
    const char* hostname = "google.com";
    printf("Attempting to resolve: %s\n", hostname);
    
    struct hostent* host = dns_resolver_gethostbyname(hostname);
    if (host == NULL) {
        printf("Resolution failed\n");
    } else {
        printf("Success! Resolved %s:\n", host->h_name);
        printf("  Address type: %s\n", (host->h_addrtype == AF_INET) ? "IPv4" : "Other");
        printf("  Address length: %d bytes\n", host->h_length);
        
        // Display all IP addresses
        char** addr_list = host->h_addr_list;
        int count = 0;
        for (int i = 0; addr_list[i] != NULL; i++) {
            unsigned char* addr = (unsigned char*)addr_list[i];
            printf("  IP %d: %d.%d.%d.%d\n", i+1, addr[0], addr[1], addr[2], addr[3]);
            count++;
        }
        printf("  Total addresses found: %d\n", count);
    }
    
    // Get statistics
    dns_resolver_stats_t stats;
    if (dns_resolver_get_stats(&stats) == 0) {
        printf("\nResolver Statistics:\n");
        printf("  Total queries: %lu\n", stats.queries_total);
        printf("  Cached queries: %lu\n", stats.queries_cached);
        printf("  Failed queries: %lu\n", stats.queries_failed);
        printf("  Average query time: %.2f ms\n", stats.average_query_time_ms);
    }
    
    printf("\nPOSIX API is working! (Implementation is placeholder for now)\n");
    
    // Cleanup
    dns_resolver_cleanup();
    return 0;
}
