#ifndef PREFETCHER_H
#define PREFETCHER_H

#include <vector>
#include <deque>
#include <unordered_map>
#include <unordered_set>
#include <cstdint>

// Forward declaration
class Cache;

// Enum for prefetcher types
enum class PrefetcherType {
    STREAM,     // Stream prefetcher (sequential blocks)
    STRIDE,     // Stride prefetcher (constant stride pattern)
    ADAPTIVE    // Adaptive (switches between stream and stride)
};

// Structure to track memory access patterns for stride prediction
struct AccessPattern {
    uint64_t lastAddress;       // Last address accessed
    int64_t lastStride;         // Last observed stride
    int confidence;             // Confidence in the stride pattern (0-100)
    
    AccessPattern() : lastAddress(0), lastStride(0), confidence(0) {}
};

class Prefetcher {
private:
    PrefetcherType type;                // Type of prefetcher
    int degree;                         // Number of blocks to prefetch (1, 2, or 4)
    int blockSize;                      // Block size in bytes
    
    // Stream prefetcher state
    std::deque<uint64_t> streamBuffer;  // Buffer of recently accessed addresses
    int streamBufferSize;               // Size of stream buffer
    
    // Stride prefetcher state
    std::unordered_map<uint64_t, AccessPattern> strideTable;  // PC -> pattern mapping
    uint64_t currentPC;                 // Current PC (simplified in our model)
    
    // Adaptive prefetcher state
    bool useStream;                     // Whether to use stream or stride prefetcher
    int streamHits;                     // Hits from stream prefetcher
    int strideHits;                     // Hits from stride prefetcher
    int adaptiveInterval;               // Interval to switch between prefetchers
    int intervalCounter;                // Counter for adaptive switching
    
    // Track prefetched addresses
    std::unordered_set<uint64_t> prefetchedAddresses;  // Set of addresses that were prefetched
    
    // Statistics
    int prefetchRequests;               // Total prefetch requests issued
    int usefulPrefetches;               // Prefetches that were actually used
    
    // Cache to prefetch into
    Cache* cache;
    
    // Helper methods
    void streamPrefetch(uint64_t address);
    void stridePrefetch(uint64_t address);
    void issuePrefetch(uint64_t address);
    
public:
    Prefetcher(PrefetcherType type, int degree, int blockSize, int streamBufferSize = 16);
    
    // Set the cache to prefetch into
    void setCache(Cache* cache);
    
    // Process a memory access and potentially trigger prefetches
    void access(uint64_t address, uint64_t pc = 0);
    
    // Notify the prefetcher that a prefetched address was used
    void notifyPrefetchUsed(uint64_t address);
    
    // Get statistics
    int getPrefetchRequests() const { return prefetchRequests; }
    int getUsefulPrefetches() const { return usefulPrefetches; }
    double getAccuracy() const;
    double getCoverage(int totalMisses) const {
        return totalMisses > 0 ? static_cast<double>(usefulPrefetches) / totalMisses : 0.0;
    }
    
    // Reset statistics
    void resetStats();
};

#endif // PREFETCHER_H