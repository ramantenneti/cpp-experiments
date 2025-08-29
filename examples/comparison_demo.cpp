#include "dns/resolver.h"
#include <iostream>
#include <chrono>
#include <vector>
#include <netdb.h>
#include <arpa/inet.h>

// Simple comparison demo showing how we'd compare our resolver with system libc
class SimpleSystemResolver {
public:
    static std::vector<std::string> resolve_with_system(const std::string& hostname) {
        std::vector<std::string> results;
        
        struct addrinfo hints{};
        struct addrinfo* result = nullptr;
        
        hints.ai_family = AF_INET;  // IPv4
        hints.ai_socktype = SOCK_STREAM;
        
        int status = getaddrinfo(hostname.c_str(), nullptr, &hints, &result);
        if (status == 0) {
            for (struct addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
                struct sockaddr_in* sockaddr_ipv4 = (struct sockaddr_in*)rp->ai_addr;
                char ip_str[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(sockaddr_ipv4->sin_addr), ip_str, INET_ADDRSTRLEN);
                results.push_back(std::string(ip_str));
            }
            freeaddrinfo(result);
        }
        
        return results;
    }
};

int main() {
    std::cout << "DNS Resolver Comparison Demo\n";
    std::cout << "============================\n\n";
    
    std::vector<std::string> test_hostnames = {
        "google.com",
        "github.com", 
        "stackoverflow.com",
        "example.com"
    };
    
    // Test system resolver
    std::cout << "Testing System Resolver (libc):\n";
    std::cout << "--------------------------------\n";
    
    for (const auto& hostname : test_hostnames) {
        std::cout << "Resolving " << hostname << ": ";
        
        auto start = std::chrono::high_resolution_clock::now();
        auto results = SimpleSystemResolver::resolve_with_system(hostname);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        if (!results.empty()) {
            std::cout << results[0] << " (+" << (results.size() - 1) << " more)";
            std::cout << " [" << duration.count() << "ms]\n";
        } else {
            std::cout << "FAILED [" << duration.count() << "ms]\n";
        }
    }
    
    std::cout << "\n";
    
    // Test our resolver
    std::cout << "Testing Our Resolver:\n";
    std::cout << "---------------------\n";
    
    dns::ResolverConfig config;
    config.nameservers = {"8.8.8.8", "1.1.1.1"};
    dns::Resolver our_resolver(config);
    
    for (const auto& hostname : test_hostnames) {
        std::cout << "Resolving " << hostname << ": ";
        
        auto start = std::chrono::high_resolution_clock::now();
        auto result = our_resolver.resolve_a(hostname);
        auto end = std::chrono::high_resolution_clock::now();
        
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        if (result && !result->empty()) {
            std::cout << dns::ipv4_to_string((*result)[0].address) << " (+" << (result->size() - 1) << " more)";
            std::cout << " [" << duration.count() << "ms]\n";
        } else {
            std::string error = result ? "NO_RECORDS" : dns::error_to_string(result.error());
            std::cout << "FAILED (" << error << ") [" << duration.count() << "ms]\n";
        }
    }
    
    std::cout << "\n";
    std::cout << "Comparison Summary:\n";
    std::cout << "- System resolver works with real DNS queries\n";
    std::cout << "- Our resolver is currently a placeholder implementation\n";
    std::cout << "- Once implemented, this framework will allow detailed performance comparison\n";
    std::cout << "- The testing structure supports both resolvers with identical interfaces\n";
    
    return 0;
}
