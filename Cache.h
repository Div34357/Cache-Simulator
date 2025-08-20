#ifndef CACHE_H
#define CACHE_H

#include <vector>
#include <unordered_map>
#include <deque>
#include <cstdint>
#include <string>
#include <cmath>
#include <cstdlib>
#include <iostream>

// Forward declaration
class VictimCache;

// Enum for replacement policies
enum class ReplacementPolicy {
    LRU,        // Least Recently Used
    FIFO,       // First In First Out
    RANDOM,     // Random Replacement
    PLRU,       // Pseudo-LRU
    NRU         // Not Recently Used
};

// Enum for write policies
enum class WritePolicy {
    WRITE_BACK,         // Write to cache, update memory only when evicted
    WRITE_THROUGH,      // Write to cache and memory simultaneously
    NO_WRITE_ALLOCATE   // On write miss, update memory but don't allocate in cache
};

// Enum for cache inclusion policy
enum class InclusionPolicy {
    NON_INCLUSIVE,      // No specific inclusion/exclusion policy
    INCLUSIVE,          // Lower level must contain all blocks in higher level
    EXCLUSIVE           // Blocks exist in only one level of the hierarchy
};

// Structure to represent a cache block
struct CacheBlock {
    uint64_t tag;           // Tag bits of the address
    bool valid;             // Valid bit
    bool dirty;             // Dirty bit (for write-back)
    bool referenced;        // Referenced bit (for NRU)
    int timestamp;          // Timestamp for LRU/FIFO
    
    CacheBlock() : tag(0), valid(false), dirty(false), referenced(false), timestamp(0) {}
};

// Structure to represent a cache set (collection of blocks)
struct CacheSet {
    std::vector<CacheBlock> blocks;  // Blocks in this set
    std::vector<bool> plruBits;      // Bits for PLRU implementation
    
    CacheSet(int associativity) : blocks(associativity) {
        // For PLRU, we need 2^n-1 bits for n-way associativity
        if (associativity > 1) {
            int bitsNeeded = associativity - 1;
            plruBits.resize(bitsNeeded, false);
        }
    }
};

class Cache {
private:
    std::string name;               // Cache name (L1, L2, etc.)
    int cacheSize;                 // Total cache size in bytes
    int blockSize;                 // Block size in bytes
    int associativity;             // Associativity (1 for direct-mapped)
    ReplacementPolicy replPolicy;  // Replacement policy
    WritePolicy writePolicy;       // Write policy
    InclusionPolicy inclPolicy;    // Inclusion policy
    
    int numSets;                   // Number of sets in the cache
    int indexBits;                 // Number of bits for index
    int offsetBits;                // Number of bits for offset
    
    std::vector<CacheSet> sets;    // Cache sets
    int accessCounter;             // Counter for timestamps
    
    Cache* nextLevelCache;         // Pointer to next level cache (if any)
    VictimCache* victimCache;      // Pointer to victim cache (if any)
    
    // Statistics
    int readHits;
    int readMisses;
    int writeHits;
    int writeMisses;
    int evictions;
    int compulsoryMisses;          // First-time access misses
    int conflictMisses;            // Misses due to set conflicts
    int capacityMisses;            // Misses due to cache size limitations
    
    // Track accessed addresses for miss classification
    std::unordered_map<uint64_t, bool> addressHistory;
    
    // Debug support
    static bool debugMode;
    
    // Helper methods
    uint64_t getTag(uint64_t address) const;
    int getSetIndex(uint64_t address) const;
    int getBlockOffset(uint64_t address) const;
    int selectVictim(const CacheSet& set) const;
    void updatePLRU(CacheSet& set, int blockIndex);
    void classifyMiss(uint64_t address, int setIndex);
    
 public:
    Cache(const std::string& name, int cacheSize, int blockSize, int associativity,
          ReplacementPolicy replPolicy, WritePolicy writePolicy, 
          InclusionPolicy inclPolicy = InclusionPolicy::NON_INCLUSIVE);
    
    // Set next level cache and victim cache
    void setNextLevelCache(Cache* nextLevel);
    void setVictimCache(VictimCache* victimCache);
    
    // Cache operations
    bool read(uint64_t address, bool fromPrefetch = false);
    bool write(uint64_t address);
    
    // Handle evictions
    void handleEviction(uint64_t address, bool dirty);
    
    // Get statistics
    int getReadHits() const { return readHits; }
    int getReadMisses() const { return readMisses; }
    int getWriteHits() const { return writeHits; }
    int getWriteMisses() const { return writeMisses; }
    int getEvictions() const { return evictions; }
    int getTotalHits() const { return readHits + writeHits; }
    int getTotalMisses() const { return readMisses + writeMisses; }
    int getCompulsoryMisses() const { return compulsoryMisses; }
    int getConflictMisses() const { return conflictMisses; }
    int getCapacityMisses() const { return capacityMisses; }
    double getHitRate() const;
    
    // Reset statistics
    void resetStats();
    
    // Get cache properties
    std::string getName() const { return name; }
    int getCacheSize() const { return cacheSize; }
    int getBlockSize() const { return blockSize; }
    int getAssociativity() const { return associativity; }
    InclusionPolicy getInclusionPolicy() const { return inclPolicy; }
    
    // Debug support
    static void setDebugMode(bool enabled) { debugMode = enabled; }
    static bool isDebugMode() { return debugMode; }
    void debugPrint(const std::string& message) const;
    
    // Check if a block is in cache without updating statistics
    bool isBlockInCache(uint64_t address) const;
    
    // Print cache contents (for debugging)
    void printCacheContents() const;
};

#endif // CACHE_H