#include "dns/cache.h"
#include <chrono>
#include <algorithm>
#include <string>
#include <vector>
#include <cctype>

namespace dns {

// Cache key generation
std::string Cache::make_key(const std::string& name, RecordType type, RecordClass cls) {
    return name + ":" + std::to_string(static_cast<uint16_t>(type)) + ":" + std::to_string(static_cast<uint16_t>(cls));
}

std::string Cache::make_key(const Query& query) {
    return make_key(query.name, query.type, query.record_class);
}

// LRUCache implementation
LRUCache::LRUCache(size_t max_entries, Duration min_ttl, Duration max_ttl)
    : max_entries_(max_entries), min_ttl_(min_ttl), max_ttl_(max_ttl) {}

void LRUCache::put(const std::string& key, const ResourceRecord& record) {
    std::vector<ResourceRecord> records{record};
    put(key, records);
}

void LRUCache::put(const std::string& key, const std::vector<ResourceRecord>& records) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    auto normalized_key = normalize_key(key);
    
    // Remove existing entry if present
    auto cache_it = cache_.find(normalized_key);
    if (cache_it != cache_.end()) {
        auto lru_it = lru_map_.find(normalized_key);
        if (lru_it != lru_map_.end()) {
            lru_list_.erase(lru_it->second);
            lru_map_.erase(lru_it);
        }
        cache_.erase(cache_it);
    }
    
    // Add new entry
    auto entry = std::make_unique<CacheEntry>(records);
    cache_[normalized_key] = std::move(entry);
    lru_list_.push_front(normalized_key);
    lru_map_[normalized_key] = lru_list_.begin();
    
    // Evict if necessary
    while (cache_.size() > max_entries_) {
        evict_lru();
    }
}

Result<std::vector<ResourceRecord>> LRUCache::get(const std::string& key, RecordType type) const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    
    auto normalized_key = normalize_key(key);
    auto it = cache_.find(normalized_key);
    
    if (it == cache_.end()) {
        misses_++;
        return dns::expected<std::vector<ResourceRecord>, Error>(Error::CacheError);
    }
    
    auto& entry = *it->second;
    if (entry.is_expired()) {
        misses_++;
        return dns::expected<std::vector<ResourceRecord>, Error>(Error::CacheError);
    }
    
    hits_++;
    entry.touch();
    move_to_front(normalized_key);
    
    // Filter by record type
    std::vector<ResourceRecord> result;
    for (const auto& record : entry.records) {
        if (record.type == type) {
            result.push_back(record);
        }
    }
    
    return dns::expected<std::vector<ResourceRecord>, Error>(std::move(result));
}

bool LRUCache::contains(const std::string& key, RecordType type) const {
    auto result = get(key, type);
    return result.has_value() && !result->empty();
}

void LRUCache::clear() {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    cache_.clear();
    lru_list_.clear();
    lru_map_.clear();
}

void LRUCache::remove(const std::string& key) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    auto normalized_key = normalize_key(key);
    auto cache_it = cache_.find(normalized_key);
    if (cache_it != cache_.end()) {
        auto lru_it = lru_map_.find(normalized_key);
        if (lru_it != lru_map_.end()) {
            lru_list_.erase(lru_it->second);
            lru_map_.erase(lru_it);
        }
        cache_.erase(cache_it);
    }
}

void LRUCache::remove(const std::string& key, RecordType type) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    auto normalized_key = normalize_key(key);
    auto cache_it = cache_.find(normalized_key);
    if (cache_it == cache_.end()) {
        return;
    }
    
    auto& entry = *cache_it->second;
    auto& records = entry.records;
    
    records.erase(
        std::remove_if(records.begin(), records.end(),
                      [type](const ResourceRecord& rr) { return rr.type == type; }),
        records.end());
    
    // Remove entire entry if no records left
    if (records.empty()) {
        auto lru_it = lru_map_.find(normalized_key);
        if (lru_it != lru_map_.end()) {
            lru_list_.erase(lru_it->second);
            lru_map_.erase(lru_it);
        }
        cache_.erase(cache_it);
    }
}

void LRUCache::cleanup_expired() {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    auto it = cache_.begin();
    while (it != cache_.end()) {
        if (it->second->is_expired()) {
            auto lru_it = lru_map_.find(it->first);
            if (lru_it != lru_map_.end()) {
                lru_list_.erase(lru_it->second);
                lru_map_.erase(lru_it);
            }
            it = cache_.erase(it);
        } else {
            ++it;
        }
    }
}

size_t LRUCache::size() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return cache_.size();
}

size_t LRUCache::memory_usage() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    size_t usage = 0;
    for (const auto& pair : cache_) {
        usage += pair.first.size();
        for (const auto& record : pair.second->records) {
            usage += record.name.size() + record.data.size() + sizeof(ResourceRecord);
        }
        usage += sizeof(CacheEntry);
    }
    return usage;
}

double LRUCache::hit_rate() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    uint64_t total = hits_ + misses_;
    return total > 0 ? static_cast<double>(hits_) / total : 0.0;
}

void LRUCache::reset_statistics() {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    hits_ = 0;
    misses_ = 0;
}

void LRUCache::set_max_entries(size_t max_entries) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    max_entries_ = max_entries;
    while (cache_.size() > max_entries_) {
        evict_lru();
    }
}

void LRUCache::set_min_ttl(Duration min_ttl) {
    min_ttl_ = min_ttl;
}

void LRUCache::set_max_ttl(Duration max_ttl) {
    max_ttl_ = max_ttl;
}

// Private helper methods
bool LRUCache::CacheEntry::is_expired() const {
    for (const auto& record : records) {
        if (record.is_expired()) {
            return true;
        }
    }
    return false;
}

Duration LRUCache::CacheEntry::remaining_ttl() const {
    Duration min_remaining{std::chrono::seconds::max()};
    for (const auto& record : records) {
        auto remaining = record.remaining_ttl();
        if (remaining < min_remaining) {
            min_remaining = remaining;
        }
    }
    return min_remaining;
}

void LRUCache::move_to_front(const std::string& key) const {
    // This is a const member but we need to modify the LRU list
    // Cast away constness since this is just a cache implementation detail
    auto& non_const_list = const_cast<LRUList&>(lru_list_);
    auto& non_const_map = const_cast<LRUMap&>(lru_map_);
    
    auto lru_it = non_const_map.find(key);
    if (lru_it != non_const_map.end()) {
        non_const_list.splice(non_const_list.begin(), non_const_list, lru_it->second);
    }
}

void LRUCache::evict_lru() {
    if (!lru_list_.empty()) {
        auto key = lru_list_.back();
        lru_list_.pop_back();
        lru_map_.erase(key);
        cache_.erase(key);
    }
}

Duration LRUCache::clamp_ttl(Duration ttl) const {
    if (ttl < min_ttl_) return min_ttl_;
    if (ttl > max_ttl_) return max_ttl_;
    return ttl;
}

std::string LRUCache::normalize_key(const std::string& key) const {
    std::string normalized = key;
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), ::tolower);
    return normalized;
}

// Factory functions
std::unique_ptr<Cache> create_lru_cache(size_t max_entries, Duration min_ttl, Duration max_ttl) {
    return std::make_unique<LRUCache>(max_entries, min_ttl, max_ttl);
}

std::unique_ptr<Cache> create_thread_safe_lru_cache(size_t max_entries, Duration min_ttl, Duration max_ttl) {
    return std::make_unique<ThreadSafeCache<LRUCache>>(max_entries, min_ttl, max_ttl);
}

std::unique_ptr<Cache> create_null_cache() {
    return std::make_unique<NullCache>();
}

} // namespace dns
