#pragma once

#include "types.h"
#include <mutex>
#include <shared_mutex>
#include <memory>
#include <unordered_map>
#include <list>
#include <string>

namespace dns {

// DNS cache interface
class Cache {
public:
    virtual ~Cache() = default;
    
    // Cache operations
    virtual void put(const std::string& key, const ResourceRecord& record) = 0;
    virtual void put(const std::string& key, const std::vector<ResourceRecord>& records) = 0;
    virtual Result<std::vector<ResourceRecord>> get(const std::string& key, RecordType type) const = 0;
    virtual bool contains(const std::string& key, RecordType type) const = 0;
    
    // Cache management
    virtual void clear() = 0;
    virtual void remove(const std::string& key) = 0;
    virtual void remove(const std::string& key, RecordType type) = 0;
    virtual void cleanup_expired() = 0;
    
    // Statistics
    virtual size_t size() const = 0;
    virtual size_t memory_usage() const = 0;
    virtual double hit_rate() const = 0;
    virtual void reset_statistics() = 0;
    
    // Cache configuration
    virtual void set_max_entries(size_t max_entries) = 0;
    virtual void set_min_ttl(Duration min_ttl) = 0;
    virtual void set_max_ttl(Duration max_ttl) = 0;
    
    // Generate cache key from query
    static std::string make_key(const std::string& name, RecordType type, RecordClass cls = RecordClass::IN);
    static std::string make_key(const Query& query);
};

// LRU cache implementation
class LRUCache : public Cache {
public:
    explicit LRUCache(size_t max_entries = 10000, 
                     Duration min_ttl = Duration{30},
                     Duration max_ttl = Duration{86400});
    ~LRUCache() override = default;
    
    // Non-copyable and non-movable due to complex internal state
    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;
    LRUCache(LRUCache&&) = delete;
    LRUCache& operator=(LRUCache&&) = delete;
    
    // Cache operations
    void put(const std::string& key, const ResourceRecord& record) override;
    void put(const std::string& key, const std::vector<ResourceRecord>& records) override;
    Result<std::vector<ResourceRecord>> get(const std::string& key, RecordType type) const override;
    bool contains(const std::string& key, RecordType type) const override;
    
    // Cache management
    void clear() override;
    void remove(const std::string& key) override;
    void remove(const std::string& key, RecordType type) override;
    void cleanup_expired() override;
    
    // Statistics
    size_t size() const override;
    size_t memory_usage() const override;
    double hit_rate() const override;
    void reset_statistics() override;
    
    // Configuration
    void set_max_entries(size_t max_entries) override;
    void set_min_ttl(Duration min_ttl) override;
    void set_max_ttl(Duration max_ttl) override;
    
private:
    struct CacheEntry {
        std::vector<ResourceRecord> records;
        TimePoint inserted_at;
        mutable TimePoint last_accessed;
        
        CacheEntry(std::vector<ResourceRecord> recs) 
            : records(std::move(recs)), inserted_at(std::chrono::steady_clock::now()),
              last_accessed(inserted_at) {}
        
        bool is_expired() const;
        Duration remaining_ttl() const;
        void touch() const { last_accessed = std::chrono::steady_clock::now(); }
    };
    
    using CacheMap = std::unordered_map<std::string, std::unique_ptr<CacheEntry>>;
    using LRUList = std::list<std::string>;
    using LRUIterator = LRUList::iterator;
    using LRUMap = std::unordered_map<std::string, LRUIterator>;
    
    mutable std::shared_mutex mutex_;
    CacheMap cache_;
    LRUList lru_list_;
    LRUMap lru_map_;
    
    size_t max_entries_;
    Duration min_ttl_;
    Duration max_ttl_;
    
    // Statistics (mutable for const methods)
    mutable uint64_t hits_ = 0;
    mutable uint64_t misses_ = 0;
    
    // Helper methods
    void move_to_front(const std::string& key) const;
    void evict_lru();
    Duration clamp_ttl(Duration ttl) const;
    std::string normalize_key(const std::string& key) const;
};

// Thread-safe cache wrapper
template<typename CacheImpl>
class ThreadSafeCache : public Cache {
public:
    template<typename... Args>
    explicit ThreadSafeCache(Args&&... args) : impl_(std::forward<Args>(args)...) {}
    
    void put(const std::string& key, const ResourceRecord& record) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.put(key, record);
    }
    
    void put(const std::string& key, const std::vector<ResourceRecord>& records) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.put(key, records);
    }
    
    Result<std::vector<ResourceRecord>> get(const std::string& key, RecordType type) const override {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return impl_.get(key, type);
    }
    
    bool contains(const std::string& key, RecordType type) const override {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return impl_.contains(key, type);
    }
    
    void clear() override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.clear();
    }
    
    void remove(const std::string& key) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.remove(key);
    }
    
    void remove(const std::string& key, RecordType type) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.remove(key, type);
    }
    
    void cleanup_expired() override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.cleanup_expired();
    }
    
    size_t size() const override {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return impl_.size();
    }
    
    size_t memory_usage() const override {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return impl_.memory_usage();
    }
    
    double hit_rate() const override {
        std::shared_lock<std::shared_mutex> lock(mutex_);
        return impl_.hit_rate();
    }
    
    void reset_statistics() override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.reset_statistics();
    }
    
    void set_max_entries(size_t max_entries) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.set_max_entries(max_entries);
    }
    
    void set_min_ttl(Duration min_ttl) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.set_min_ttl(min_ttl);
    }
    
    void set_max_ttl(Duration max_ttl) override {
        std::unique_lock<std::shared_mutex> lock(mutex_);
        impl_.set_max_ttl(max_ttl);
    }
    
private:
    mutable std::shared_mutex mutex_;
    CacheImpl impl_;
};

// Null cache implementation (no caching)
class NullCache : public Cache {
public:
    void put(const std::string&, const ResourceRecord&) override {}
    void put(const std::string&, const std::vector<ResourceRecord>&) override {}
    Result<std::vector<ResourceRecord>> get(const std::string&, RecordType) const override {
        return dns::expected<std::vector<ResourceRecord>, Error>(Error::CacheError);
    }
    bool contains(const std::string&, RecordType) const override { return false; }
    
    void clear() override {}
    void remove(const std::string&) override {}
    void remove(const std::string&, RecordType) override {}
    void cleanup_expired() override {}
    
    size_t size() const override { return 0; }
    size_t memory_usage() const override { return 0; }
    double hit_rate() const override { return 0.0; }
    void reset_statistics() override {}
    
    void set_max_entries(size_t) override {}
    void set_min_ttl(Duration) override {}
    void set_max_ttl(Duration) override {}
};

// Factory functions
std::unique_ptr<Cache> create_lru_cache(size_t max_entries = 10000,
                                       Duration min_ttl = Duration{30},
                                       Duration max_ttl = Duration{86400});

std::unique_ptr<Cache> create_thread_safe_lru_cache(size_t max_entries = 10000,
                                                   Duration min_ttl = Duration{30},
                                                   Duration max_ttl = Duration{86400});

std::unique_ptr<Cache> create_null_cache();

} // namespace dns
