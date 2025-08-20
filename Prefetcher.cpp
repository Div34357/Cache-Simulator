#include "Prefetcher.h"
#include "Cache.h"

Prefetcher::Prefetcher(PrefetcherType type, int degree, int blockSize, int streamBufferSize)
    : type(type), degree(degree), blockSize(blockSize), streamBufferSize(streamBufferSize),
      currentPC(0), useStream(true), streamHits(0), strideHits(0),
      adaptiveInterval(100), intervalCounter(0), // Reduced interval for faster adaptation
      prefetchRequests(0), usefulPrefetches(0), cache(nullptr) {
}

void Prefetcher::setCache(Cache* cache) {
    this->cache = cache;
}

void Prefetcher::access(uint64_t address, uint64_t pc) {
    // Align address to block boundary
    uint64_t blockAddress = (address / blockSize) * blockSize;
    
    // Check if this access was a prefetched block
    auto it = prefetchedAddresses.find(blockAddress);
    if (it != prefetchedAddresses.end()) {
        // This was a prefetched block that is now being used
        usefulPrefetches++;
        prefetchedAddresses.erase(it);
        
        // Notify which type of prefetch was useful
        if (type == PrefetcherType::ADAPTIVE) {
            if (useStream) {
                streamHits++;
            } else {
                strideHits++;
            }
        }
    }
    
    // Update PC for stride prefetcher
    currentPC = pc;
    
    // Process based on prefetcher type
    switch (type) {
        case PrefetcherType::STREAM:
            streamPrefetch(blockAddress);
            break;
            
        case PrefetcherType::STRIDE:
            stridePrefetch(blockAddress);
            break;
            
        case PrefetcherType::ADAPTIVE:
            // Increment interval counter
            intervalCounter++;
            
            // Switch between stream and stride based on effectiveness
            if (intervalCounter >= adaptiveInterval) {
                // Switch based on which has more hits
                useStream = (streamHits >= strideHits);
                
                // Reset counters
                streamHits = 0;
                strideHits = 0;
                intervalCounter = 0;
            }
            
            // Use the selected prefetcher
            if (useStream) {
                streamPrefetch(blockAddress);
            } else {
                stridePrefetch(blockAddress);
            }
            break;
    }
}

void Prefetcher::streamPrefetch(uint64_t blockAddress) {
    // Add current block to stream buffer
    streamBuffer.push_back(blockAddress);
    
    // Keep stream buffer at the specified size
    if (streamBuffer.size() > streamBufferSize) {
        streamBuffer.pop_front();
    }
    
    // Need at least 3 addresses to detect a reliable stream (increased from 2)
    if (streamBuffer.size() < 3) {
        return;
    }
    
    // Check if the last three accesses form a sequential pattern
    uint64_t lastAddr = streamBuffer[streamBuffer.size() - 1];
    uint64_t prevAddr = streamBuffer[streamBuffer.size() - 2];
    uint64_t prevPrevAddr = streamBuffer[streamBuffer.size() - 3];
    
    // Only prefetch if we have a consistent pattern (two consecutive sequential accesses)
    if (lastAddr == prevAddr + blockSize && prevAddr == prevPrevAddr + blockSize) {
        for (int i = 1; i <= degree; i++) {
            uint64_t prefetchAddr = lastAddr + i * blockSize;
            issuePrefetch(prefetchAddr);
        }
    }
}

void Prefetcher::stridePrefetch(uint64_t blockAddress) {
    // Get or create the access pattern for this PC
    AccessPattern& pattern = strideTable[currentPC];
    
    // If this is not the first access for this PC
    if (pattern.lastAddress != 0) {
        // Calculate the current stride
        int64_t currentStride = static_cast<int64_t>(blockAddress) - static_cast<int64_t>(pattern.lastAddress);
        
        // Update confidence based on stride consistency
        if (currentStride == pattern.lastStride) {
            // Same stride as before, increase confidence
            pattern.confidence = std::min(100, pattern.confidence + 25);
        } else {
            // Different stride, decrease confidence
            pattern.confidence = std::max(0, pattern.confidence - 25);
            // Update the stride
            pattern.lastStride = currentStride;
        }
        
        // If confidence is high enough, issue prefetches
        if (pattern.confidence >= 50) {
            for (int i = 1; i <= degree; i++) {
                uint64_t prefetchAddr = blockAddress + i * currentStride;
                // Don't prefetch negative or invalid addresses
                if (prefetchAddr >= blockAddress) { // Ensure we're not going backwards
                    issuePrefetch(prefetchAddr);
                }
            }
        }
    }
    
    // Update the last address
    pattern.lastAddress = blockAddress;
}

void Prefetcher::issuePrefetch(uint64_t address) {
    // Don't prefetch invalid addresses
    if (address == 0) {
        return;
    }
    
    // Don't prefetch addresses that are already in the prefetch table
    if (prefetchedAddresses.find(address) != prefetchedAddresses.end()) {
        return;
    }
    
    // Check if the block is already in the cache (avoid useless prefetches)
    if (cache != nullptr) {
        if (cache->isBlockInCache(address)) {
            return; // Block already in cache, don't prefetch
        }
        
        // Issue the prefetch
        prefetchRequests++;
        prefetchedAddresses.insert(address);
        cache->read(address, true); // true indicates this is a prefetch
    }
}

void Prefetcher::notifyPrefetchUsed(uint64_t address) {
    // This method is now redundant as we track useful prefetches in the access method
    // But we'll keep it for backward compatibility
    usefulPrefetches++;
    
    // For adaptive prefetcher, track which type of prefetch was useful
    if (type == PrefetcherType::ADAPTIVE) {
        if (useStream) {
            streamHits++;
        } else {
            strideHits++;
        }
    }
}

double Prefetcher::getAccuracy() const {
    if (prefetchRequests == 0) {
        return 0.0;
    }
    return static_cast<double>(usefulPrefetches) / prefetchRequests;
}

void Prefetcher::resetStats() {
    prefetchRequests = 0;
    usefulPrefetches = 0;
    streamHits = 0;
    strideHits = 0;
    prefetchedAddresses.clear();
}