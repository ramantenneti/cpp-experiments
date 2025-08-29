#pragma once

#include "dns/resolver.h"
#include "dns/posix.h"
#include <gtest/gtest.h>
#include <chrono>
#include <memory>
#include <vector>
#include <sys/socket.h>
#include <netdb.h>

// Framework for comparing our DNS resolver with the system resolver
namespace dns::test {

// Results from DNS resolution attempts
struct ResolveResult {
    bool success = false;
    int error_code = 0;
    std::vector<std::string> addresses;
    std::chrono::microseconds duration{0};
    std::string error_message;
    
    // Constructor for success
    ResolveResult(std::vector<std::string> addrs, std::chrono::microseconds dur)
        : success(true), addresses(std::move(addrs)), duration(dur) {}
    
    // Constructor for failure
    ResolveResult(int err, std::string msg, std::chrono::microseconds dur)
        : success(false), error_code(err), duration(dur), error_message(std::move(msg)) {}
};

// Abstract interface for DNS resolvers (system vs ours)
class ResolverInterface {
public:
    virtual ~ResolverInterface() = default;
    
    // Basic resolution methods
    virtual ResolveResult resolve_a(const std::string& hostname) = 0;
    virtual ResolveResult resolve_aaaa(const std::string& hostname) = 0;
    virtual ResolveResult reverse_lookup_v4(const std::string& ip) = 0;
    virtual ResolveResult reverse_lookup_v6(const std::string& ip) = 0;
    
    // POSIX-style methods
    virtual ResolveResult gethostbyname_test(const std::string& hostname) = 0;
    virtual ResolveResult gethostbyname2_test(const std::string& hostname, int family) = 0;
    virtual ResolveResult getaddrinfo_test(const std::string& hostname, const std::string& service = "") = 0;
    virtual ResolveResult getnameinfo_test(const std::string& ip, int port = 0) = 0;
    
    // Performance testing
    virtual std::vector<ResolveResult> resolve_multiple(const std::vector<std::string>& hostnames) = 0;
    virtual ResolveResult resolve_with_timeout(const std::string& hostname, std::chrono::seconds timeout) = 0;
    
    // Cache testing
    virtual void clear_cache() {}
    virtual size_t cache_size() const { return 0; }
    
    // Configuration
    virtual void set_nameservers(const std::vector<std::string>& servers) {}
    virtual void set_timeout(std::chrono::seconds timeout) {}
    
    // Get resolver name for test output
    virtual std::string name() const = 0;
};

// Wrapper for system resolver (libc)
class SystemResolver : public ResolverInterface {
public:
    SystemResolver();
    ~SystemResolver() override = default;
    
    ResolveResult resolve_a(const std::string& hostname) override;
    ResolveResult resolve_aaaa(const std::string& hostname) override;
    ResolveResult reverse_lookup_v4(const std::string& ip) override;
    ResolveResult reverse_lookup_v6(const std::string& ip) override;
    
    ResolveResult gethostbyname_test(const std::string& hostname) override;
    ResolveResult gethostbyname2_test(const std::string& hostname, int family) override;
    ResolveResult getaddrinfo_test(const std::string& hostname, const std::string& service) override;
    ResolveResult getnameinfo_test(const std::string& ip, int port) override;
    
    std::vector<ResolveResult> resolve_multiple(const std::vector<std::string>& hostnames) override;
    ResolveResult resolve_with_timeout(const std::string& hostname, std::chrono::seconds timeout) override;
    
    std::string name() const override { return "System libc"; }

private:
    ResolveResult do_getaddrinfo(const std::string& hostname, int family, const std::string& service = "");
    std::vector<std::string> extract_addresses(const struct addrinfo* ai, int family);
};

// Wrapper for our DNS resolver
class OurResolver : public ResolverInterface {
public:
    explicit OurResolver(const dns::ResolverConfig& config = {});
    ~OurResolver() override = default;
    
    ResolveResult resolve_a(const std::string& hostname) override;
    ResolveResult resolve_aaaa(const std::string& hostname) override;
    ResolveResult reverse_lookup_v4(const std::string& ip) override;
    ResolveResult reverse_lookup_v6(const std::string& ip) override;
    
    ResolveResult gethostbyname_test(const std::string& hostname) override;
    ResolveResult gethostbyname2_test(const std::string& hostname, int family) override;
    ResolveResult getaddrinfo_test(const std::string& hostname, const std::string& service) override;
    ResolveResult getnameinfo_test(const std::string& ip, int port) override;
    
    std::vector<ResolveResult> resolve_multiple(const std::vector<std::string>& hostnames) override;
    ResolveResult resolve_with_timeout(const std::string& hostname, std::chrono::seconds timeout) override;
    
    void clear_cache() override;
    size_t cache_size() const override;
    
    void set_nameservers(const std::vector<std::string>& servers) override;
    void set_timeout(std::chrono::seconds timeout) override;
    
    std::string name() const override { return "Our DNS Resolver"; }

private:
    std::unique_ptr<dns::Resolver> resolver_;
    dns::ResolverConfig config_;
    
    template<typename T>
    ResolveResult convert_result(const dns::Result<std::vector<T>>& result, 
                               std::chrono::microseconds duration);
    ResolveResult convert_error(dns::Error error, std::chrono::microseconds duration);
};

// Comparison framework
class ComparisonFramework {
public:
    explicit ComparisonFramework(bool enable_logging = true);
    
    // Add resolvers to compare
    void add_resolver(std::unique_ptr<ResolverInterface> resolver);
    
    // Test cases
    void compare_basic_resolution(const std::vector<std::string>& hostnames);
    void compare_performance(const std::vector<std::string>& hostnames, int iterations = 10);
    void compare_error_handling(const std::vector<std::string>& invalid_hostnames);
    void compare_ipv6_resolution(const std::vector<std::string>& hostnames);
    void compare_reverse_dns(const std::vector<std::string>& ips);
    void compare_posix_compatibility(const std::vector<std::string>& hostnames);
    
    // Stress testing
    void stress_test_concurrent(const std::vector<std::string>& hostnames, int thread_count = 10);
    void stress_test_many_queries(const std::vector<std::string>& hostnames, int query_count = 1000);
    
    // Analysis and reporting
    struct ComparisonStats {
        std::string resolver_name;
        size_t total_queries = 0;
        size_t successful_queries = 0;
        size_t failed_queries = 0;
        std::chrono::microseconds total_time{0};
        std::chrono::microseconds avg_time{0};
        std::chrono::microseconds min_time{std::chrono::microseconds::max()};
        std::chrono::microseconds max_time{0};
        double success_rate = 0.0;
        
        void update(const ResolveResult& result);
        void finalize();
    };
    
    std::vector<ComparisonStats> get_statistics() const;
    void print_comparison_report() const;
    void generate_csv_report(const std::string& filename) const;
    
    // Utilities
    static std::vector<std::string> get_test_hostnames();
    static std::vector<std::string> get_test_ips();
    static std::vector<std::string> get_invalid_hostnames();
    
private:
    std::vector<std::unique_ptr<ResolverInterface>> resolvers_;
    mutable std::vector<ComparisonStats> stats_;
    bool enable_logging_;
    
    void log_result(const std::string& resolver_name, const std::string& query, 
                   const ResolveResult& result);
    void init_stats();
};

// Google Test assertion helpers
#define ASSERT_RESOLVE_SUCCESS(result) \
    ASSERT_TRUE((result).success) << "Resolution failed: " << (result).error_message

#define EXPECT_RESOLVE_SUCCESS(result) \
    EXPECT_TRUE((result).success) << "Resolution failed: " << (result).error_message

#define ASSERT_ADDRESSES_NOT_EMPTY(result) \
    ASSERT_FALSE((result).addresses.empty()) << "No addresses returned"

#define EXPECT_ADDRESSES_NOT_EMPTY(result) \
    EXPECT_FALSE((result).addresses.empty()) << "No addresses returned"

#define ASSERT_SIMILAR_PERFORMANCE(result1, result2, tolerance_percent) \
    do { \
        auto diff = std::abs((result1).duration.count() - (result2).duration.count()); \
        auto max_duration = std::max((result1).duration.count(), (result2).duration.count()); \
        double percent_diff = (double)diff / max_duration * 100.0; \
        ASSERT_LE(percent_diff, tolerance_percent) \
            << "Performance difference too large: " << percent_diff << "%"; \
    } while(0)

// Test fixtures
class ResolverComparisonTest : public ::testing::Test {
protected:
    void SetUp() override;
    void TearDown() override;
    
    std::unique_ptr<ComparisonFramework> framework_;
    std::unique_ptr<SystemResolver> system_resolver_;
    std::unique_ptr<OurResolver> our_resolver_;
};

} // namespace dns::test
