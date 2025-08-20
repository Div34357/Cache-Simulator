#include "Cache.h"
#include "VictimCache.h"
#include <climits>

// Initialize static debug flag
bool Cache::debugMode = false;

Cache::Cache(const std::string& name, int cacheSize, int blockSize, int associativity,
             ReplacementPolicy replPolicy, WritePolicy writePolicy, InclusionPolicy inclPolicy)
    : name(name), cacheSize(cacheSize), blockSize(blockSize), associativity(associativity),
      replPolicy(replPolicy), writePolicy(writePolicy), inclPolicy(inclPolicy),
      nextLevelCache(nullptr), victimCache(nullptr),
      readHits(0), readMisses(0), writeHits(0), writeMisses(0), evictions(0),
      compulsoryMisses(0), conflictMisses(0), capacityMisses(0), accessCounter(0) {
    
    // Calculate number of sets
    numSets = cacheSize / (blockSize * associativity);
    
    // Calculate number of bits for index and offset
    offsetBits = log2(blockSize);
    indexBits = log2(numSets);
    
    // Initialize cache sets
    sets.resize(numSets, CacheSet(associativity));
}

void Cache::setNextLevelCache(Cache* nextLevel) {
    nextLevelCache = nextLevel;
}

void Cache::setVictimCache(VictimCache* vcache) {
    victimCache = vcache;
}

uint64_t Cache::getTag(uint64_t address) const {
    return address >> (indexBits + offsetBits);
}

int Cache::getSetIndex(uint64_t address) const {
    return (address >> offsetBits) & ((1 << indexBits) - 1);
}

int Cache::getBlockOffset(uint64_t address) const {
    return address & ((1 << offsetBits) - 1);
}

void Cache::classifyMiss(uint64_t address, int setIndex) {
    // Use block address for tracking (remove offset bits)
    uint64_t blockAddress = address >> offsetBits;
    
    // Check if this block has been accessed before
    if (addressHistory.find(blockAddress) == addressHistory.end()) {
        // First time access - compulsory miss
        compulsoryMisses++;
        addressHistory[blockAddress] = true;
        return;
    }
    
    // Check if the set is full
    bool setFull = true;
    for (const auto& block : sets[setIndex].blocks) {
        if (!block.valid) {
            setFull = false;
            break;
        }
    }
    
    // If the set is full, it's a conflict miss
    // Otherwise, it's a capacity miss
    if (setFull) {
        conflictMisses++;
    } else {
        capacityMisses++;
    }
}

int Cache::selectVictim(const CacheSet& set) const {
    // Find an invalid block if available
    for (size_t i = 0; i < set.blocks.size(); i++) {
        if (!set.blocks[i].valid) {
            return i;
        }
    }
    
    // All blocks are valid, use replacement policy
    switch (replPolicy) {
        case ReplacementPolicy::LRU: {
            // Find block with smallest timestamp (least recently used)
            int lruIndex = 0;
            int minTimestamp = set.blocks[0].timestamp;
            
            for (size_t i = 1; i < set.blocks.size(); i++) {
                if (set.blocks[i].timestamp < minTimestamp) {
                    minTimestamp = set.blocks[i].timestamp;
                    lruIndex = i;
                }
            }
            return lruIndex;
        }
        
        case ReplacementPolicy::FIFO: {
            // Find block with smallest timestamp (first in)
            int fifoIndex = 0;
            int minTimestamp = set.blocks[0].timestamp;
            
            for (size_t i = 1; i < set.blocks.size(); i++) {
                if (set.blocks[i].timestamp < minTimestamp) {
                    minTimestamp = set.blocks[i].timestamp;
                    fifoIndex = i;
                }
            }
            return fifoIndex;
        }
        
        case ReplacementPolicy::RANDOM: {
            // Choose a random block
            return rand() % set.blocks.size();
        }
        
        case ReplacementPolicy::PLRU: {
            // Implement Pseudo-LRU tree traversal
            if (set.blocks.size() == 2) {
                // For 2-way, just use the bit directly
                return set.plruBits[0] ? 0 : 1;
            } else {
                // For n-way (power of 2), traverse the tree
                int node = 0;
                int way = 0;
                int depth = log2(set.blocks.size());
                
                for (int i = 0; i < depth; i++) {
                    if (set.plruBits[node]) {
                        // Go right
                        way = way * 2 + 1;
                        node = node * 2 + 2;
                    } else {
                        // Go left
                        way = way * 2;
                        node = node * 2 + 1;
                    }
                    
                    // Check if we're out of bounds
                    if (node >= set.plruBits.size()) {
                        break;
                    }
                }
                
                return way;
            }
        }
        
        case ReplacementPolicy::NRU: {
            // Not Recently Used: prefer blocks that haven't been referenced
            for (size_t i = 0; i < set.blocks.size(); i++) {
                if (!set.blocks[i].referenced) {
                    return i;
                }
            }
            
            // If all blocks have been referenced, clear all referenced bits and pick the first one
            for (size_t i = 0; i < set.blocks.size(); i++) {
                const_cast<CacheBlock&>(set.blocks[i]).referenced = false;
            }
            return 0;
        }
        
        default:
            return 0; // Default to first block
    }
}

void Cache::updatePLRU(CacheSet& set, int blockIndex) {
    if (replPolicy != ReplacementPolicy::PLRU || set.blocks.size() <= 1) {
        return;
    }
    
    if (set.blocks.size() == 2) {
        // For 2-way, just flip the bit
        set.plruBits[0] = !set.plruBits[0];
    } else {
        // For n-way (power of 2), update the tree
        int node = 0;
        int depth = log2(set.blocks.size());
        int way = blockIndex;
        
        for (int i = 0; i < depth; i++) {
            // Check if we go left or right
            bool goRight = (way >> (depth - i - 1)) & 1;
            
            // Update the bit: point away from the accessed block
            set.plruBits[node] = !goRight;
            
            // Move to the next level in the tree
            node = node * 2 + (goRight ? 2 : 1);
            
            // Check if we're out of bounds
            if (node >= set.plruBits.size()) {
                break;
            }
        }
    }
}

bool Cache::read(uint64_t address, bool fromPrefetch) {
    uint64_t tag = getTag(address);
    int setIndex = getSetIndex(address);
    CacheSet& set = sets[setIndex];
    
    if (debugMode && !fromPrefetch) {
        debugPrint("READ 0x" + std::to_string(address) + " (tag=0x" + std::to_string(tag) + ", set=" + std::to_string(setIndex) + ")");
    }
    
    // Check if block is in cache
    for (size_t i = 0; i < set.blocks.size(); i++) {
        if (set.blocks[i].valid && set.blocks[i].tag == tag) {
            // Cache hit
            if (!fromPrefetch) {
                readHits++;
                debugPrint("HIT in way " + std::to_string(i));
                
                // Update access information based on replacement policy
                if (replPolicy == ReplacementPolicy::LRU) {
                    set.blocks[i].timestamp = accessCounter++;
                }
                
                if (replPolicy == ReplacementPolicy::NRU) {
                    set.blocks[i].referenced = true;
                }
                
                if (replPolicy == ReplacementPolicy::PLRU) {
                    updatePLRU(set, i);
                }
            }
            return true;
        }
    }
    
    // Cache miss
    if (!fromPrefetch) {
        readMisses++;
        debugPrint("MISS");
        classifyMiss(address, setIndex);
        
        // Check victim cache before going to next level
        if (victimCache != nullptr) {
            bool dirty = false;
            if (victimCache->lookup(address, &dirty)) {
                debugPrint("HIT in victim cache");
                // Hit in victim cache - move block from victim cache to main cache
                int victimIndex = selectVictim(set);
                CacheBlock& victim = set.blocks[victimIndex];
                
                // Handle eviction if the victim block is valid
                if (victim.valid) {
                    // Construct the full address of the victim block
                    uint64_t victimAddress = (victim.tag << (indexBits + offsetBits)) | 
                                            (setIndex << offsetBits);
                    handleEviction(victimAddress, victim.dirty);
                }
                
                // Update the victim block with data from victim cache
                victim.tag = tag;
                victim.valid = true;
                victim.dirty = dirty;
                victim.referenced = (replPolicy == ReplacementPolicy::NRU);
                
                // Update timestamp for LRU or FIFO
                if (replPolicy == ReplacementPolicy::LRU || replPolicy == ReplacementPolicy::FIFO) {
                    victim.timestamp = accessCounter++;
                }
                
                // Update PLRU bits if using PLRU
                if (replPolicy == ReplacementPolicy::PLRU) {
                    updatePLRU(set, victimIndex);
                }
                
                // Remove from victim cache (it's now in main cache)
                // This is handled implicitly by the victim cache's LRU mechanism
                
                return true; // Count as a hit since we found it in victim cache
            }
        }
    }
    
    // Check next level cache if available
    if (nextLevelCache != nullptr) {
        nextLevelCache->read(address, fromPrefetch);
    }
    
    // Allocate block in cache (unless it's a prefetch that we decide not to allocate)
    if (!fromPrefetch || (fromPrefetch && rand() % 100 < 80)) { // 80% chance to allocate prefetched blocks
        int victimIndex = selectVictim(set);
        CacheBlock& victim = set.blocks[victimIndex];
        
        // Handle eviction if the victim block is valid
        if (victim.valid) {
            // Construct the full address of the victim block
            uint64_t victimAddress = (victim.tag << (indexBits + offsetBits)) | 
                                     (setIndex << offsetBits);
            handleEviction(victimAddress, victim.dirty);
        }
        
        // Update the victim block
        victim.tag = tag;
        victim.valid = true;
        victim.dirty = false;
        victim.referenced = (replPolicy == ReplacementPolicy::NRU);
        
        // Update timestamp for LRU or FIFO
        if (replPolicy == ReplacementPolicy::LRU || replPolicy == ReplacementPolicy::FIFO) {
            victim.timestamp = accessCounter++;
        }
        
        // Update PLRU bits if using PLRU
        if (replPolicy == ReplacementPolicy::PLRU) {
            updatePLRU(set, victimIndex);
        }
        
        // For exclusive caches, remove the block from lower level if it exists there
        if (inclPolicy == InclusionPolicy::EXCLUSIVE && nextLevelCache != nullptr) {
            // This would require a more complex implementation to track and invalidate
            // blocks in the lower level cache. For simplicity, we'll skip this for now.
        }
    }
    
    return false;
}

void Cache::handleEviction(uint64_t address, bool dirty) {
    evictions++;
    
    // If we have a victim cache and this is L1, insert the evicted block into victim cache
    if (victimCache != nullptr && name == "L1") {
        victimCache->insert(address, dirty);
    }
    // If write-back policy and block is dirty, write back to next level
    else if (writePolicy == WritePolicy::WRITE_BACK && dirty && nextLevelCache != nullptr) {
        nextLevelCache->write(address);
    }
    // For inclusive policy, we must keep the block in lower levels
    else if (inclPolicy == InclusionPolicy::INCLUSIVE && nextLevelCache != nullptr) {
        // Ensure the block exists in the next level cache
        if (!nextLevelCache->read(address, true)) {
            // If not in next level, insert it
            nextLevelCache->write(address);
        }
    }
}

bool Cache::write(uint64_t address) {
    uint64_t tag = getTag(address);
    int setIndex = getSetIndex(address);
    CacheSet& set = sets[setIndex];
    
    // Check if block is in cache
    for (size_t i = 0; i < set.blocks.size(); i++) {
        if (set.blocks[i].valid && set.blocks[i].tag == tag) {
            // Cache hit
            writeHits++;
            
            // Update block based on write policy
            if (writePolicy == WritePolicy::WRITE_BACK) {
                set.blocks[i].dirty = true;
            } else if (writePolicy == WritePolicy::WRITE_THROUGH && nextLevelCache != nullptr) {
                // Write through to next level
                nextLevelCache->write(address);
            }
            
            // Update access information based on replacement policy
            if (replPolicy == ReplacementPolicy::LRU) {
                set.blocks[i].timestamp = accessCounter++;
            }
            
            if (replPolicy == ReplacementPolicy::NRU) {
                set.blocks[i].referenced = true;
            }
            
            if (replPolicy == ReplacementPolicy::PLRU) {
                updatePLRU(set, i);
            }
            
            return true;
        }
    }
    
    // Cache miss
    writeMisses++;
    classifyMiss(address, setIndex);
    
    // Check victim cache before going to next level
    if (victimCache != nullptr) {
        bool dirty = false;
        if (victimCache->lookup(address, &dirty)) {
            // Hit in victim cache - move block from victim cache to main cache
            int victimIndex = selectVictim(set);
            CacheBlock& victim = set.blocks[victimIndex];
            
            // Handle eviction if the victim block is valid
            if (victim.valid) {
                // Construct the full address of the victim block
                uint64_t victimAddress = (victim.tag << (indexBits + offsetBits)) | 
                                        (setIndex << offsetBits);
                handleEviction(victimAddress, victim.dirty);
            }
            
            // Update the victim block with data from victim cache
            victim.tag = tag;
            victim.valid = true;
            victim.dirty = true; // It's a write, so mark as dirty
            victim.referenced = (replPolicy == ReplacementPolicy::NRU);
            
            // Update timestamp for LRU or FIFO
            if (replPolicy == ReplacementPolicy::LRU || replPolicy == ReplacementPolicy::FIFO) {
                victim.timestamp = accessCounter++;
            }
            
            // Update PLRU bits if using PLRU
            if (replPolicy == ReplacementPolicy::PLRU) {
                updatePLRU(set, victimIndex);
            }
            
            // For write-through, propagate the write to next level
            if (writePolicy == WritePolicy::WRITE_THROUGH && nextLevelCache != nullptr) {
                nextLevelCache->write(address);
            }
            
            return true; // Count as a hit since we found it in victim cache
        }
    }
    
    // Handle write miss based on write policy
    if (writePolicy == WritePolicy::NO_WRITE_ALLOCATE) {
        // Don't allocate in cache, just write to next level
        if (nextLevelCache != nullptr) {
            nextLevelCache->write(address);
        }
        return false;
    } else {
        // For write-back and write-through, allocate the block
        // First read the block into cache
        if (nextLevelCache != nullptr) {
            nextLevelCache->read(address);
        }
        
        // Now find a place to put it
        int victimIndex = selectVictim(set);
        CacheBlock& victim = set.blocks[victimIndex];
        
        // Handle eviction if the victim block is valid
        if (victim.valid) {
            // Construct the full address of the victim block
            uint64_t victimAddress = (victim.tag << (indexBits + offsetBits)) | 
                                     (setIndex << offsetBits);
            handleEviction(victimAddress, victim.dirty);
        }
        
        // Update the victim block
        victim.tag = tag;
        victim.valid = true;
        victim.referenced = (replPolicy == ReplacementPolicy::NRU);
        
        // Set dirty bit based on write policy
        if (writePolicy == WritePolicy::WRITE_BACK) {
            victim.dirty = true;
        } else if (writePolicy == WritePolicy::WRITE_THROUGH && nextLevelCache != nullptr) {
            // Write through to next level
            nextLevelCache->write(address);
            victim.dirty = false;
        }
        
        // Update timestamp for LRU or FIFO
        if (replPolicy == ReplacementPolicy::LRU || replPolicy == ReplacementPolicy::FIFO) {
            victim.timestamp = accessCounter++;
        }
        
        // Update PLRU bits if using PLRU
        if (replPolicy == ReplacementPolicy::PLRU) {
            updatePLRU(set, victimIndex);
        }
        
        return false;
    }
}

double Cache::getHitRate() const {
    int totalAccesses = readHits + readMisses + writeHits + writeMisses;
    if (totalAccesses == 0) {
        return 0.0;
    }
    return static_cast<double>(readHits + writeHits) / totalAccesses;
}

void Cache::resetStats() {
    readHits = 0;
    readMisses = 0;
    writeHits = 0;
    writeMisses = 0;
    evictions = 0;
    compulsoryMisses = 0;
    conflictMisses = 0;
    capacityMisses = 0;
    addressHistory.clear();
}

void Cache::debugPrint(const std::string& message) const {
    if (debugMode) {
        std::cout << "[" << name << "] " << message << std::endl;
    }
}

bool Cache::isBlockInCache(uint64_t address) const {
    uint64_t tag = getTag(address);
    int setIndex = getSetIndex(address);
    const CacheSet& set = sets[setIndex];
    
    // Check if block is in cache
    for (size_t i = 0; i < set.blocks.size(); i++) {
        if (set.blocks[i].valid && set.blocks[i].tag == tag) {
            return true;
        }
    }
    return false;
}

void Cache::printCacheContents() const {
    if (!debugMode) return;
    
    std::cout << "[" << name << "] Cache Contents:" << std::endl;
    for (int setIdx = 0; setIdx < numSets; setIdx++) {
        const CacheSet& set = sets[setIdx];
        bool hasValidBlocks = false;
        
        for (size_t wayIdx = 0; wayIdx < set.blocks.size(); wayIdx++) {
            if (set.blocks[wayIdx].valid) {
                hasValidBlocks = true;
                break;
            }
        }
        
        if (hasValidBlocks) {
            std::cout << "  Set " << setIdx << ": ";
            for (size_t wayIdx = 0; wayIdx < set.blocks.size(); wayIdx++) {
                const CacheBlock& block = set.blocks[wayIdx];
                if (block.valid) {
                    std::cout << "[Way" << wayIdx << ": Tag=0x" << std::hex << block.tag 
                              << (block.dirty ? " D" : " C") << "] ";
                }
            }
            std::cout << std::dec << std::endl;
        }
    }
}