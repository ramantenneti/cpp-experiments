#pragma once

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <resolv.h>

#ifdef __cplusplus
extern "C" {
#endif

// DNS resolver library information
#define DNS_RESOLVER_VERSION_MAJOR 1
#define DNS_RESOLVER_VERSION_MINOR 0
#define DNS_RESOLVER_VERSION_PATCH 0

// Initialize our DNS resolver library (replaces/supplements res_init)
int dns_resolver_init(void);
void dns_resolver_cleanup(void);

// Configuration functions
int dns_resolver_set_nameserver(const char* server);
int dns_resolver_add_nameserver(const char* server);
int dns_resolver_set_timeout(int timeout_seconds);
int dns_resolver_set_retries(int max_retries);

// Enhanced versions of standard POSIX functions
// These functions can be used as drop-in replacements

// gethostbyname family - deprecated but still widely used
struct hostent* dns_resolver_gethostbyname(const char* name);
struct hostent* dns_resolver_gethostbyname2(const char* name, int family);
struct hostent* dns_resolver_gethostbyaddr(const void* addr, socklen_t len, int family);

// Modern getaddrinfo family - preferred approach
int dns_resolver_getaddrinfo(const char* hostname, const char* service,
                            const struct addrinfo* hints, struct addrinfo** result);
void dns_resolver_freeaddrinfo(struct addrinfo* result);
int dns_resolver_getnameinfo(const struct sockaddr* addr, socklen_t addrlen,
                            char* host, socklen_t hostlen,
                            char* serv, socklen_t servlen, int flags);

// Low-level resolver functions (compatible with libresolv)
int dns_resolver_query(const char* name, int dns_class, int type, 
                      unsigned char* answer, int anslen);
int dns_resolver_search(const char* name, int dns_class, int type,
                       unsigned char* answer, int anslen);
int dns_resolver_querydomain(const char* name, const char* domain,
                            int dns_class, int type, unsigned char* answer, int anslen);

// Helper functions for parsing DNS responses
int dns_resolver_dn_expand(const unsigned char* msg, const unsigned char* eom,
                          const unsigned char* src, char* dst, int dstsiz);
int dns_resolver_dn_comp(const char* src, unsigned char* dst, int dstsiz,
                        unsigned char** dnptrs, unsigned char** lastdnptr);

// Cache management functions
void dns_resolver_flush_cache(void);
int dns_resolver_cache_lookup(const char* name, int type, unsigned char* answer, int anslen);

// Statistics and debugging
typedef struct {
    unsigned long queries_total;
    unsigned long queries_cached;
    unsigned long queries_failed;
    unsigned long queries_timeout;
    unsigned long bytes_sent;
    unsigned long bytes_received;
    double average_query_time_ms;
} dns_resolver_stats_t;

int dns_resolver_get_stats(dns_resolver_stats_t* stats);
void dns_resolver_reset_stats(void);

// Error handling
const char* dns_resolver_strerror(int error_code);
int dns_resolver_get_last_error(void);

// Thread safety control
int dns_resolver_set_thread_safe(int enable);
int dns_resolver_is_thread_safe(void);

// Compatibility macros - these can be used to override system functions
// Define DNS_RESOLVER_OVERRIDE_SYSTEM to enable these
#ifdef DNS_RESOLVER_OVERRIDE_SYSTEM
#define gethostbyname(name) dns_resolver_gethostbyname(name)
#define gethostbyname2(name, family) dns_resolver_gethostbyname2(name, family)
#define gethostbyaddr(addr, len, family) dns_resolver_gethostbyaddr(addr, len, family)
#define getaddrinfo(hostname, service, hints, result) dns_resolver_getaddrinfo(hostname, service, hints, result)
#define freeaddrinfo(result) dns_resolver_freeaddrinfo(result)
#define getnameinfo(addr, addrlen, host, hostlen, serv, servlen, flags) \
    dns_resolver_getnameinfo(addr, addrlen, host, hostlen, serv, servlen, flags)
#define res_query(name, dns_class, type, answer, anslen) dns_resolver_query(name, dns_class, type, answer, anslen)
#define res_search(name, dns_class, type, answer, anslen) dns_resolver_search(name, dns_class, type, answer, anslen)
#define res_querydomain(name, domain, dns_class, type, answer, anslen) \
    dns_resolver_querydomain(name, domain, dns_class, type, answer, anslen)
#endif

// Extended functionality beyond POSIX
// Async versions with callbacks
typedef void (*dns_resolver_callback_t)(int status, const void* result, void* user_data);

int dns_resolver_getaddrinfo_async(const char* hostname, const char* service,
                                  const struct addrinfo* hints,
                                  dns_resolver_callback_t callback, void* user_data);

int dns_resolver_getnameinfo_async(const struct sockaddr* addr, socklen_t addrlen,
                                  dns_resolver_callback_t callback, void* user_data);

// DNS over HTTPS/TLS support (if compiled in)
#ifdef DNS_RESOLVER_ENABLE_DOH
int dns_resolver_enable_doh(const char* url);
int dns_resolver_disable_doh(void);
#endif

#ifdef DNS_RESOLVER_ENABLE_DOT
int dns_resolver_enable_dot(const char* hostname, int port);
int dns_resolver_disable_dot(void);
#endif

// DNSSEC support (if compiled in)
#ifdef DNS_RESOLVER_ENABLE_DNSSEC
int dns_resolver_enable_dnssec_validation(int enable);
int dns_resolver_get_dnssec_status(const char* name, int* status);
#endif

#ifdef __cplusplus
}
#endif
