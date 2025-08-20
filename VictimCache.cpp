#include "VictimCache.h"
#include <climits>

VictimCache::VictimCache(int size, int blockSize)
    : size(size), blockSize(blockSize), hits(0), misses(0), accessCounter(0) {
    entries.resize(size);
}

bool VictimCache::lookup(uint64_t address, bool* dirty) {
    // In victim cache, we use the block address as the tag
    uint64_t tag = (address / blockSize) * blockSize;
    
    // Search for the tag in the victim cache
    for (int i = 0; i < size; i++) {
        if (entries[i].valid && entries[i].tag == tag) {
            // Hit in victim cache
            hits++;
            
            // Return dirty status
            if (dirty != nullptr) {
                *dirty = entries[i].dirty;
            }
            
            // Update LRU information
            entries[i].timestamp = accessCounter++;
            
            // Remove from victim cache since it's moving back to main cache
            entries[i].valid = false;
            
            return true;
        }
    }
    
    // Miss in victim cache
    misses++;
    return false;
}

void VictimCache::insert(uint64_t address, bool dirty) {
    uint64_t tag = (address / blockSize) * blockSize;
    
    // Check if the block is already in the victim cache
    for (int i = 0; i < size; i++) {
        if (entries[i].valid && entries[i].tag == tag) {
            // Update existing entry
            entries[i].dirty = entries[i].dirty || dirty; // Set dirty if either was dirty
            entries[i].timestamp = accessCounter++;
            return;
        }
    }
    
    // Find an invalid entry first, then LRU entry
    int replaceIndex = -1;
    int minTimestamp = INT_MAX;
    
    for (int i = 0; i < size; i++) {
        if (!entries[i].valid) {
            replaceIndex = i;
            break;
        }
        if (entries[i].timestamp < minTimestamp) {
            minTimestamp = entries[i].timestamp;
            replaceIndex = i;
        }
    }
    
    // Replace the selected entry
    entries[replaceIndex].tag = tag;
    entries[replaceIndex].valid = true;
    entries[replaceIndex].dirty = dirty;
    entries[replaceIndex].timestamp = accessCounter++;
}

double VictimCache::getHitRate() const {
    int totalAccesses = hits + misses;
    if (totalAccesses == 0) {
        return 0.0;
    }
    return static_cast<double>(hits) / totalAccesses;
}

void VictimCache::resetStats() {
    hits = 0;
    misses = 0;
}