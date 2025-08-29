#include "dns/types.h"
#include <stdexcept>
#include <algorithm>

namespace dns {

// ResourceRecord implementations
bool ResourceRecord::is_expired() const noexcept {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<Duration>(now - cached_at);
    return elapsed >= ttl;
}

Duration ResourceRecord::remaining_ttl() const noexcept {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<Duration>(now - cached_at);
    if (elapsed >= ttl) {
        return Duration{0};
    }
    return ttl - elapsed;
}

// Record type constructors
ARecord::ARecord(const ResourceRecord& rr) {
    if (rr.data.size() != 4) {
        throw std::invalid_argument("Invalid A record data size");
    }
    std::copy(rr.data.begin(), rr.data.end(), address.begin());
}

AAAARecord::AAAARecord(const ResourceRecord& rr) {
    if (rr.data.size() != 16) {
        throw std::invalid_argument("Invalid AAAA record data size");
    }
    std::copy(rr.data.begin(), rr.data.end(), address.begin());
}

MXRecord::MXRecord(const ResourceRecord& rr) {
    if (rr.data.size() < 3) { // At least priority + 1 char domain
        throw std::invalid_argument("Invalid MX record data size");
    }
    priority = (rr.data[0] << 8) | rr.data[1];
    // TODO: Parse domain name from remaining data
    exchange = "example.com"; // Placeholder
}

TXTRecord::TXTRecord(const ResourceRecord& rr) {
    // TODO: Parse TXT record format (length-prefixed strings)
    strings.push_back("placeholder");
}

CNAMERecord::CNAMERecord(const ResourceRecord& rr) {
    // TODO: Parse domain name from data
    canonical_name = "example.com"; // Placeholder
}

PTRRecord::PTRRecord(const ResourceRecord& rr) {
    // TODO: Parse domain name from data
    domain_name = "example.com"; // Placeholder
}

SRVRecord::SRVRecord(const ResourceRecord& rr) {
    if (rr.data.size() < 7) { // Priority + weight + port + minimal domain
        throw std::invalid_argument("Invalid SRV record data size");
    }
    priority = (rr.data[0] << 8) | rr.data[1];
    weight = (rr.data[2] << 8) | rr.data[3];
    port = (rr.data[4] << 8) | rr.data[5];
    // TODO: Parse domain name from remaining data
    target = "example.com"; // Placeholder
}

// Response helper methods
Error Response::get_error() const noexcept {
    switch (flags.response_code) {
        case 0: return Error::Success;
        case 1: return Error::FormatError;
        case 2: return Error::ServerFailure;
        case 3: return Error::NameError;
        case 4: return Error::NotImplemented;
        case 5: return Error::Refused;
        default: return Error::ServerFailure;
    }
}

std::vector<ResourceRecord> Response::get_records(RecordType type) const {
    std::vector<ResourceRecord> result;
    for (const auto& record : answers) {
        if (record.type == type) {
            result.push_back(record);
        }
    }
    return result;
}

} // namespace dns
