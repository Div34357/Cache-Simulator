#ifndef VICTIM_CACHE_H
#define VICTIM_CACHE_H

#include <vector>
#include <cstdint>
#include <string>

// Structure to represent a victim cache entry
struct VictimCacheEntry {
    uint64_t tag;       // Full tag (includes index bits from main cache)
    bool valid;         // Valid bit
    bool dirty;         // Dirty bit
    int timestamp;      // For LRU replacement
    
    VictimCacheEntry() : tag(0), valid(false), dirty(false), timestamp(0) {}
};

class VictimCache {
private:
    int size;                           // Number of entries
    int blockSize;                      // Block size in bytes
    std::vector<VictimCacheEntry> entries;  // Victim cache entries
    int accessCounter;                  // Counter for timestamps
    
    // Statistics
    int hits;
    int misses;
    
public:
    VictimCache(int size, int blockSize);
    
    // Victim cache operations
    bool lookup(uint64_t address, bool* dirty);
    void insert(uint64_t address, bool dirty);
    
    // Get statistics
    int getHits() const { return hits; }
    int getMisses() const { return misses; }
    double getHitRate() const;
    
    // Reset statistics
    void resetStats();
};

#endif // VICTIM_CACHE_H