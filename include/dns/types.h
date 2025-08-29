#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <chrono>
#include <span>
#include <array>

// C++23 std::expected compatibility
#if __cpp_lib_expected >= 202202L
#include <expected>
namespace dns {
    template<typename T, typename E>
    using expected = std::expected<T, E>;
}
#else
// Simple expected implementation for older compilers
namespace dns {
    template<typename T, typename E>
    class expected {
    private:
        union {
            T value_;
            E error_;
        };
        bool has_value_;
        
    public:
        constexpr expected(const T& value) : value_(value), has_value_(true) {}
        constexpr expected(T&& value) : value_(std::move(value)), has_value_(true) {}
        constexpr expected(const E& error) : error_(error), has_value_(false) {}
        constexpr expected(E&& error) : error_(std::move(error)), has_value_(false) {}
        
        ~expected() {
            if (has_value_) {
                value_.~T();
            } else {
                error_.~E();
            }
        }
        
        // Copy constructor
        expected(const expected& other) : has_value_(other.has_value_) {
            if (has_value_) {
                new(&value_) T(other.value_);
            } else {
                new(&error_) E(other.error_);
            }
        }
        
        // Move constructor
        expected(expected&& other) noexcept : has_value_(other.has_value_) {
            if (has_value_) {
                new(&value_) T(std::move(other.value_));
            } else {
                new(&error_) E(std::move(other.error_));
            }
        }
        
        constexpr bool has_value() const noexcept { return has_value_; }
        constexpr explicit operator bool() const noexcept { return has_value_; }
        
        constexpr T& value() & { return value_; }
        constexpr const T& value() const& { return value_; }
        constexpr T&& value() && { return std::move(value_); }
        constexpr const T&& value() const&& { return std::move(value_); }
        
        constexpr E& error() & { return error_; }
        constexpr const E& error() const& { return error_; }
        constexpr E&& error() && { return std::move(error_); }
        constexpr const E&& error() const&& { return std::move(error_); }
        
        constexpr T& operator*() & { return value_; }
        constexpr const T& operator*() const& { return value_; }
        constexpr T&& operator*() && { return std::move(value_); }
        constexpr const T&& operator*() const&& { return std::move(value_); }
        
        constexpr T* operator->() { return &value_; }
        constexpr const T* operator->() const { return &value_; }
    };
}
#endif

namespace dns {

// DNS error codes
enum class Error {
    Success = 0,
    FormatError = 1,
    ServerFailure = 2,
    NameError = 3,
    NotImplemented = 4,
    Refused = 5,
    // Extended errors
    NetworkError = 100,
    Timeout = 101,
    InvalidResponse = 102,
    CacheError = 103,
    InvalidArgument = 104,
    OutOfMemory = 105
};

// DNS record types
enum class RecordType : uint16_t {
    A = 1,      // IPv4 address
    NS = 2,     // Name server
    CNAME = 5,  // Canonical name
    SOA = 6,    // Start of authority
    PTR = 12,   // Pointer record
    MX = 15,    // Mail exchange
    TXT = 16,   // Text record
    AAAA = 28,  // IPv6 address
    SRV = 33,   // Service record
    NAPTR = 35, // Naming authority pointer
    OPT = 41,   // EDNS0 option
    DS = 43,    // Delegation signer
    RRSIG = 46, // Resource record signature
    NSEC = 47,  // Next secure
    DNSKEY = 48,// DNS key
    NSEC3 = 50, // Next secure v3
    TLSA = 52,  // Transport layer security association
    CAA = 257   // Certification authority authorization
};

// DNS record classes
enum class RecordClass : uint16_t {
    IN = 1,     // Internet
    CS = 2,     // CSNET (obsolete)
    CH = 3,     // Chaos
    HS = 4      // Hesiod
};

// DNS query flags
struct QueryFlags {
    bool recursion_desired : 1;
    bool truncation : 1;
    bool authoritative_answer : 1;
    bool authenticated_data : 1;
    bool checking_disabled : 1;
    uint8_t opcode : 4;  // Standard query = 0
    uint8_t response_code : 4;
    
    // Constructor with defaults
    QueryFlags() : recursion_desired(true), truncation(false), 
                   authoritative_answer(false), authenticated_data(false),
                   checking_disabled(false), opcode(0), response_code(0) {}
};

// IPv4 address representation
using IPv4Address = std::array<uint8_t, 4>;

// IPv6 address representation  
using IPv6Address = std::array<uint8_t, 16>;

// DNS name representation
using DnsName = std::string;

// Time point for TTL calculations
using TimePoint = std::chrono::steady_clock::time_point;
using Duration = std::chrono::seconds;

// DNS resource record base
struct ResourceRecord {
    DnsName name;
    RecordType type;
    RecordClass record_class = RecordClass::IN;
    Duration ttl{0};
    std::vector<uint8_t> data;
    TimePoint cached_at;
    
    // Convenience methods
    bool is_expired() const noexcept;
    Duration remaining_ttl() const noexcept;
};

// Specific record types
struct ARecord {
    IPv4Address address;
    
    explicit ARecord(const ResourceRecord& rr);
    explicit ARecord(IPv4Address addr) : address(addr) {}
};

struct AAAARecord {
    IPv6Address address;
    
    explicit AAAARecord(const ResourceRecord& rr);
    explicit AAAARecord(IPv6Address addr) : address(addr) {}
};

struct MXRecord {
    uint16_t priority;
    DnsName exchange;
    
    explicit MXRecord(const ResourceRecord& rr);
    MXRecord(uint16_t prio, DnsName exch) : priority(prio), exchange(std::move(exch)) {}
};

struct TXTRecord {
    std::vector<std::string> strings;
    
    explicit TXTRecord(const ResourceRecord& rr);
    explicit TXTRecord(std::vector<std::string> txt) : strings(std::move(txt)) {}
};

struct CNAMERecord {
    DnsName canonical_name;
    
    explicit CNAMERecord(const ResourceRecord& rr);
    explicit CNAMERecord(DnsName name) : canonical_name(std::move(name)) {}
};

struct PTRRecord {
    DnsName domain_name;
    
    explicit PTRRecord(const ResourceRecord& rr);
    explicit PTRRecord(DnsName name) : domain_name(std::move(name)) {}
};

struct SRVRecord {
    uint16_t priority;
    uint16_t weight;
    uint16_t port;
    DnsName target;
    
    explicit SRVRecord(const ResourceRecord& rr);
    SRVRecord(uint16_t prio, uint16_t w, uint16_t p, DnsName tgt) 
        : priority(prio), weight(w), port(p), target(std::move(tgt)) {}
};

// DNS query/response
struct Query {
    DnsName name;
    RecordType type;
    RecordClass record_class = RecordClass::IN;
};

struct Response {
    uint16_t transaction_id;
    QueryFlags flags;
    std::vector<Query> questions;
    std::vector<ResourceRecord> answers;
    std::vector<ResourceRecord> authority;
    std::vector<ResourceRecord> additional;
    
    // Convenience methods
    bool has_error() const noexcept { return flags.response_code != 0; }
    Error get_error() const noexcept;
    std::vector<ResourceRecord> get_records(RecordType type) const;
};

// Result type for operations that can fail
template<typename T>
using Result = dns::expected<T, Error>;

// Configuration for resolver
struct ResolverConfig {
    std::vector<std::string> nameservers = {"8.8.8.8", "8.8.4.4"};
    uint16_t port = 53;
    Duration timeout{5};
    uint16_t max_retries = 3;
    bool use_tcp_fallback = true;
    bool enable_edns0 = true;
    uint16_t edns0_buffer_size = 4096;
    bool enable_cache = true;
    size_t cache_max_entries = 10000;
    Duration cache_min_ttl{30};
    Duration cache_max_ttl{86400}; // 24 hours
};

} // namespace dns
