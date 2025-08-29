#pragma once

#include "types.h"
#include <memory>
#include <future>
#include <functional>

namespace dns {

// Forward declarations
class Cache;
class PacketBuilder;
class PacketParser;

// Async callback type
using ResolveCallback = std::function<void(Result<Response>)>;

// Main DNS resolver class
class Resolver {
public:
    explicit Resolver(ResolverConfig config = {});
    ~Resolver();
    
    // Non-copyable but movable
    Resolver(const Resolver&) = delete;
    Resolver& operator=(const Resolver&) = delete;
    Resolver(Resolver&&) noexcept = default;
    Resolver& operator=(Resolver&&) noexcept = default;
    
    // Synchronous resolution methods
    Result<Response> resolve(const Query& query);
    Result<Response> resolve(const std::string& name, RecordType type, RecordClass cls = RecordClass::IN);
    
    // Convenience methods for common record types
    Result<std::vector<ARecord>> resolve_a(const std::string& name);
    Result<std::vector<AAAARecord>> resolve_aaaa(const std::string& name);
    Result<std::vector<MXRecord>> resolve_mx(const std::string& name);
    Result<std::vector<TXTRecord>> resolve_txt(const std::string& name);
    Result<std::vector<CNAMERecord>> resolve_cname(const std::string& name);
    Result<std::vector<PTRRecord>> resolve_ptr(const std::string& name);
    Result<std::vector<SRVRecord>> resolve_srv(const std::string& name);
    
    // Reverse DNS lookup
    Result<std::string> reverse_lookup(const IPv4Address& addr);
    Result<std::string> reverse_lookup(const IPv6Address& addr);
    
    // Asynchronous resolution methods
    std::future<Result<Response>> resolve_async(const Query& query);
    std::future<Result<Response>> resolve_async(const std::string& name, RecordType type, RecordClass cls = RecordClass::IN);
    
    // Callback-based async methods
    void resolve_async(const Query& query, ResolveCallback callback);
    void resolve_async(const std::string& name, RecordType type, ResolveCallback callback, RecordClass cls = RecordClass::IN);
    
    // Configuration management
    void set_config(const ResolverConfig& config);
    const ResolverConfig& get_config() const noexcept;
    
    // Cache management
    void clear_cache();
    size_t cache_size() const;
    
    // Statistics
    struct Statistics {
        uint64_t queries_total = 0;
        uint64_t queries_cached = 0;
        uint64_t queries_failed = 0;
        uint64_t queries_timeout = 0;
        uint64_t bytes_sent = 0;
        uint64_t bytes_received = 0;
        Duration average_query_time{0};
    };
    
    Statistics get_statistics() const;
    void reset_statistics();
    
private:
    class Impl;
    std::unique_ptr<Impl> pimpl_;
};

// Global resolver instance for C API compatibility
Resolver& get_global_resolver();
void set_global_resolver_config(const ResolverConfig& config);

// Utility functions
std::string error_to_string(Error error);
std::string record_type_to_string(RecordType type);
std::string ipv4_to_string(const IPv4Address& addr);
std::string ipv6_to_string(const IPv6Address& addr);
IPv4Address string_to_ipv4(const std::string& str);
IPv6Address string_to_ipv6(const std::string& str);

// Validation functions
bool is_valid_hostname(const std::string& hostname);
bool is_valid_ipv4(const std::string& ip);
bool is_valid_ipv6(const std::string& ip);

} // namespace dns
