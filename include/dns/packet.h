#pragma once

#include "types.h"
#include <optional>
#include <unordered_map>

// Use system std::span since we have C++23
#include <span>
namespace dns {
    template<typename T>
    using span = std::span<T>;
}

namespace dns {

// DNS packet structure constants
constexpr size_t DNS_HEADER_SIZE = 12;
constexpr size_t DNS_MAX_PACKET_SIZE = 65535;
constexpr size_t DNS_MAX_UDP_SIZE = 512;
constexpr size_t DNS_MAX_LABEL_SIZE = 63;
constexpr size_t DNS_MAX_NAME_SIZE = 255;

// DNS header structure (wire format)
struct __attribute__((packed)) DnsHeader {
    uint16_t id;           // Transaction ID
    uint16_t flags;        // Flags
    uint16_t questions;    // Number of questions
    uint16_t answers;      // Number of answer RRs
    uint16_t authority;    // Number of authority RRs
    uint16_t additional;   // Number of additional RRs
};

// DNS packet parser
class PacketParser {
public:
    explicit PacketParser(dns::span<const uint8_t> data);
    
    // Parse the entire packet
    Result<Response> parse();
    
    // Parse individual components
    Result<DnsHeader> parse_header();
    Result<Query> parse_question();
    Result<ResourceRecord> parse_resource_record();
    
    // Utility methods
    Result<std::string> parse_name();
    Result<std::string> parse_name_at(size_t offset);
    
    // Current position management
    size_t position() const noexcept { return pos_; }
    void set_position(size_t pos) { pos_ = pos; }
    bool at_end() const noexcept { return pos_ >= data_.size(); }
    size_t remaining() const noexcept { return data_.size() - pos_; }
    
    // Read primitive types (network byte order)
    Result<uint8_t> read_uint8();
    Result<uint16_t> read_uint16();
    Result<uint32_t> read_uint32();
    Result<std::vector<uint8_t>> read_bytes(size_t count);
    
private:
    dns::span<const uint8_t> data_;
    size_t pos_ = 0;
    
    // Helper for name decompression
    Result<std::string> parse_name_internal(std::vector<size_t>& visited_offsets);
    bool is_pointer(uint8_t byte) const { return (byte & 0xC0) == 0xC0; }
    uint16_t get_pointer_offset(uint16_t pointer) const { return pointer & 0x3FFF; }
};

// DNS packet builder
class PacketBuilder {
public:
    explicit PacketBuilder(uint16_t transaction_id = 0);
    
    // Build query packet
    Result<std::vector<uint8_t>> build_query(const Query& query, const QueryFlags& flags = {});
    Result<std::vector<uint8_t>> build_query(const std::vector<Query>& queries, const QueryFlags& flags = {});
    
    // Build response packet
    Result<std::vector<uint8_t>> build_response(const Response& response);
    
    // Low-level building methods
    void write_header(const DnsHeader& header);
    void write_question(const Query& query);
    void write_resource_record(const ResourceRecord& rr);
    void write_name(const std::string& name);
    
    // Write primitive types (network byte order)
    void write_uint8(uint8_t value);
    void write_uint16(uint16_t value);
    void write_uint32(uint32_t value);
    void write_bytes(dns::span<const uint8_t> data);
    
    // Get current packet data
    std::vector<uint8_t> data() const { return buffer_; }
    size_t size() const { return buffer_.size(); }
    void clear() { buffer_.clear(); name_offsets_.clear(); }
    
private:
    std::vector<uint8_t> buffer_;
    std::unordered_map<std::string, uint16_t> name_offsets_; // For name compression
    
    // Name compression support
    void write_name_compressed(const std::string& name);
    std::vector<std::string> split_name(const std::string& name);
};

// Utility functions for DNS packet manipulation
class PacketUtils {
public:
    // Validate DNS packet structure
    static bool is_valid_packet(dns::span<const uint8_t> data);
    static bool is_query_packet(dns::span<const uint8_t> data);
    static bool is_response_packet(dns::span<const uint8_t> data);
    
    // Extract basic packet information without full parsing
    static std::optional<uint16_t> get_transaction_id(dns::span<const uint8_t> data);
    static std::optional<QueryFlags> get_flags(dns::span<const uint8_t> data);
    static std::optional<uint16_t> get_question_count(dns::span<const uint8_t> data);
    static std::optional<uint16_t> get_answer_count(dns::span<const uint8_t> data);
    
    // DNS name validation and normalization
    static bool is_valid_dns_name(const std::string& name);
    static std::string normalize_dns_name(const std::string& name);
    static std::string to_wire_format(const std::string& name);
    static std::string from_wire_format(dns::span<const uint8_t> data);
    
    // Record type specific data parsing
    static Result<ARecord> parse_a_record(dns::span<const uint8_t> data);
    static Result<AAAARecord> parse_aaaa_record(dns::span<const uint8_t> data);
    static Result<MXRecord> parse_mx_record(dns::span<const uint8_t> data, dns::span<const uint8_t> packet);
    static Result<TXTRecord> parse_txt_record(dns::span<const uint8_t> data);
    static Result<CNAMERecord> parse_cname_record(dns::span<const uint8_t> data, dns::span<const uint8_t> packet);
    static Result<PTRRecord> parse_ptr_record(dns::span<const uint8_t> data, dns::span<const uint8_t> packet);
    static Result<SRVRecord> parse_srv_record(dns::span<const uint8_t> data, dns::span<const uint8_t> packet);
    
    // Record type specific data serialization
    static std::vector<uint8_t> serialize_a_record(const ARecord& record);
    static std::vector<uint8_t> serialize_aaaa_record(const AAAARecord& record);
    static std::vector<uint8_t> serialize_mx_record(const MXRecord& record);
    static std::vector<uint8_t> serialize_txt_record(const TXTRecord& record);
    static std::vector<uint8_t> serialize_cname_record(const CNAMERecord& record);
    static std::vector<uint8_t> serialize_ptr_record(const PTRRecord& record);
    static std::vector<uint8_t> serialize_srv_record(const SRVRecord& record);
    
    // EDNS0 support
    static Result<ResourceRecord> create_edns0_record(uint16_t buffer_size, uint8_t version = 0);
    static bool is_edns0_record(const ResourceRecord& rr);
    static std::optional<uint16_t> get_edns0_buffer_size(const ResourceRecord& rr);
};

} // namespace dns
