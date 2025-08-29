#include "dns/resolver.h"
#include <iostream>
#include <string>

int main() {
    std::cout << "DNS Resolver Library Demo\n";
    std::cout << "========================\n\n";
    
    try {
        // Create a resolver instance
        dns::ResolverConfig config;
        config.nameservers = {"8.8.8.8", "1.1.1.1"};
        config.timeout = dns::Duration{5};
        
        dns::Resolver resolver(config);
        
        // Demonstrate basic functionality (even though not fully implemented yet)
        std::cout << "Resolver initialized with nameservers:\n";
        for (const auto& ns : config.nameservers) {
            std::cout << "  - " << ns << "\n";
        }
        std::cout << "\n";
        
        // Try to resolve a hostname (this will return "not implemented" for now)
        std::string hostname = "google.com";
        std::cout << "Attempting to resolve: " << hostname << "\n";
        
        auto result = resolver.resolve_a(hostname);
        if (result) {
            std::cout << "Success! Found " << result->size() << " A records\n";
            for (const auto& record : *result) {
                std::cout << "  - " << dns::ipv4_to_string(record.address) << "\n";
            }
        } else {
            std::cout << "Resolution failed: " << dns::error_to_string(result.error()) << "\n";
        }
        
        // Display statistics
        auto stats = resolver.get_statistics();
        std::cout << "\nResolver Statistics:\n";
        std::cout << "  Total queries: " << stats.queries_total << "\n";
        std::cout << "  Cached queries: " << stats.queries_cached << "\n";
        std::cout << "  Failed queries: " << stats.queries_failed << "\n";
        std::cout << "  Cache size: " << resolver.cache_size() << "\n";
        
        std::cout << "\nLibrary is working! (Implementation is placeholder for now)\n";
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
