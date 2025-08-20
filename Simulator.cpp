#include "Simulator.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>

Simulator::Simulator()
    : l1HitLatency(1), l2HitLatency(10), l3HitLatency(30), memoryLatency(100),
      victimCacheHitLatency(2), writeBufferLatency(5),
      totalAccesses(0), totalCycles(0),
      loggingMode(LoggingMode::SUMMARY), enableVisualization(false), enableBenchmark(false) {
}

void Simulator::configureCache(int level, int size, int blockSize, int associativity,
                              ReplacementPolicy replPolicy, WritePolicy writePolicy,
                              InclusionPolicy inclPolicy) {
    // Ensure we're adding caches in order
    if (level != caches.size() + 1) {
        std::cerr << "Error: Caches must be configured in order (L1, L2, L3)" << std::endl;
        return;
    }
    
    // Create the new cache
    std::string cacheName = "L" + std::to_string(level);
    std::unique_ptr<Cache> cache = std::make_unique<Cache>(cacheName, size, blockSize, 
                                                         associativity, replPolicy, writePolicy, inclPolicy);
    
    // Connect to previous level cache if it exists
    if (!caches.empty()) {
        caches.back()->setNextLevelCache(cache.get());
    }
    
    // Add to the cache hierarchy
    caches.push_back(std::move(cache));
}

void Simulator::configureVictimCache(int size, int blockSize) {
    if (size > 0) {
        victimCache = std::make_unique<VictimCache>(size, blockSize);
        
        // Connect victim cache to L1 cache if it exists
        if (!caches.empty()) {
            caches[0]->setVictimCache(victimCache.get());
        }
    }
}

void Simulator::configurePrefetcher(PrefetcherType type, int degree, int blockSize) {
    prefetcher = std::make_unique<Prefetcher>(type, degree, blockSize);
    
    // Connect prefetcher to L1 cache
    if (!caches.empty()) {
        prefetcher->setCache(caches[0].get());
    }
}

void Simulator::configureLatencies(int l1Latency, int l2Latency, int l3Latency, int memLatency,
                                  int victimLatency, int writeBufferLat) {
    l1HitLatency = l1Latency;
    l2HitLatency = l2Latency;
    l3HitLatency = l3Latency;
    memoryLatency = memLatency;
    victimCacheHitLatency = victimLatency;
    writeBufferLatency = writeBufferLat;
}

void Simulator::processAccess(char type, uint64_t address) {
    totalAccesses++;
    
    // Create access result for logging
    AccessResult result;
    result.refNumber = totalAccesses;
    result.operation = type;
    result.address = address;
    result.hit = false;
    result.hitLocation = "Memory";
    result.missType = "";
    result.victimUsed = false;
    result.prefetchHit = false;
    
    // Store initial cache states for miss classification
    int initialCompulsoryMisses = 0, initialConflictMisses = 0, initialCapacityMisses = 0;
    int initialVictimHits = 0;
    
    if (!caches.empty()) {
        initialCompulsoryMisses = caches[0]->getCompulsoryMisses();
        initialConflictMisses = caches[0]->getConflictMisses();
        initialCapacityMisses = caches[0]->getCapacityMisses();
    }
    
    if (victimCache) {
        initialVictimHits = victimCache->getHits();
    }
    
    // Process based on access type
    if (type == 'R' || type == 'r') {
        // Read access
        if (!caches.empty()) {
            bool l1Hit = caches[0]->read(address);
            
            if (l1Hit) {
                result.hit = true;
                result.hitLocation = "L1";
            } else {
                // Check if victim cache was used
                if (victimCache && victimCache->getHits() > initialVictimHits) {
                    result.hit = true;
                    result.hitLocation = "Victim";
                    result.victimUsed = true;
                } else if (caches.size() > 1) {
                    // Check L2 hit
                    int l2InitialHits = caches[1]->getTotalHits();
                    // L2 was already accessed during L1 miss processing
                    if (caches[1]->getTotalHits() > l2InitialHits) {
                        result.hitLocation = "L2";
                    }
                }
                
                // Determine miss type
                if (caches[0]->getCompulsoryMisses() > initialCompulsoryMisses) {
                    result.missType = "Compulsory";
                } else if (caches[0]->getConflictMisses() > initialConflictMisses) {
                    result.missType = "Conflict";
                } else if (caches[0]->getCapacityMisses() > initialCapacityMisses) {
                    result.missType = "Capacity";
                }
            }
            
            // If prefetcher is configured, notify it of the access
            if (prefetcher) {
                int initialPrefetches = prefetcher->getPrefetchRequests();
                prefetcher->access(address);
                
                // Record prefetch addresses (simplified - would need prefetcher modification for exact addresses)
                if (prefetcher->getPrefetchRequests() > initialPrefetches) {
                    // Estimate prefetch addresses based on sequential pattern
                    uint64_t blockSize = caches[0]->getBlockSize();
                    uint64_t blockAddr = (address / blockSize) * blockSize;
                    for (int i = 1; i <= 2; i++) { // Assuming degree 2
                        result.prefetchAddresses.push_back(blockAddr + i * blockSize);
                    }
                }
            }
        }
    } else if (type == 'W' || type == 'w') {
        // Write access
        if (!caches.empty()) {
            bool l1Hit = caches[0]->write(address);
            
            if (l1Hit) {
                result.hit = true;
                result.hitLocation = "L1";
            } else {
                // Check if victim cache was used
                if (victimCache && victimCache->getHits() > initialVictimHits) {
                    result.hit = true;
                    result.hitLocation = "Victim";
                    result.victimUsed = true;
                } else if (caches.size() > 1) {
                    // Check L2 hit
                    result.hitLocation = "L2";
                }
                
                // Determine miss type
                if (caches[0]->getCompulsoryMisses() > initialCompulsoryMisses) {
                    result.missType = "Compulsory";
                } else if (caches[0]->getConflictMisses() > initialConflictMisses) {
                    result.missType = "Conflict";
                } else if (caches[0]->getCapacityMisses() > initialCapacityMisses) {
                    result.missType = "Capacity";
                }
            }
            
            // If prefetcher is configured, notify it of the access
            if (prefetcher) {
                prefetcher->access(address);
            }
        }
    }
    
    // Store access result for detailed logging
    if (loggingMode == LoggingMode::TRACE || loggingMode == LoggingMode::VERBOSE) {
        accessLog.push_back(result);
        
        // Print immediately for trace mode
        if (loggingMode == LoggingMode::TRACE || loggingMode == LoggingMode::VERBOSE) {
            printAccessResult(result);
        }
    }
}

void Simulator::runSimulation(const std::string& traceFile) {
    std::ifstream trace(traceFile);
    if (!trace.is_open()) {
        std::cerr << "Error: Could not open trace file " << traceFile << std::endl;
        return;
    }
    
    std::string line;
    while (std::getline(trace, line)) {
        std::istringstream iss(line);
        char type;
        std::string addressStr;
        
        if (iss >> type >> addressStr) {
            // Convert hex address to uint64_t
            uint64_t address = std::stoull(addressStr, nullptr, 16);
            processAccess(type, address);
        }
    }
    
    trace.close();
}

void Simulator::printResults() const {
    std::cout << "--- Cache Simulation Results ---" << std::endl;
    
    // Print cache statistics
    for (size_t i = 0; i < caches.size(); i++) {
        const Cache* cache = caches[i].get();
        std::cout << cache->getName() << " Hits: " << cache->getTotalHits()
                  << ", Misses: " << cache->getTotalMisses()
                  << ", Hit Rate: " << std::fixed << std::setprecision(2)
                  << (cache->getHitRate() * 100.0) << "%" << std::endl;
        
        // Print miss classification if this is L1
        if (i == 0) {
            std::cout << "  Miss Classification: Compulsory: " << cache->getCompulsoryMisses()
                      << ", Conflict: " << cache->getConflictMisses()
                      << ", Capacity: " << cache->getCapacityMisses() << std::endl;
        }
    }
    
    // Print victim cache statistics if configured
    if (victimCache) {
        std::cout << "Victim Cache Hits: " << victimCache->getHits()
                  << ", Misses: " << victimCache->getMisses()
                  << ", Hit Rate: " << std::fixed << std::setprecision(2)
                  << (victimCache->getHitRate() * 100.0) << "%" << std::endl;
        
        // Calculate conflict misses saved by victim cache
        if (!caches.empty()) {
            int totalL1Misses = caches[0]->getTotalMisses();
            if (totalL1Misses > 0) {
                double missReduction = static_cast<double>(victimCache->getHits()) / 
                                     totalL1Misses * 100.0;
                std::cout << "  Miss Reduction: " << std::fixed << std::setprecision(2)
                          << missReduction << "%" << std::endl;
            }
            
            if (caches[0]->getConflictMisses() > 0) {
                double conflictReduction = static_cast<double>(victimCache->getHits()) / 
                                         caches[0]->getConflictMisses() * 100.0;
                std::cout << "  Conflict Miss Reduction: " << std::fixed << std::setprecision(2)
                          << conflictReduction << "%" << std::endl;
            }
        }
    }
    
    // Print prefetcher statistics if configured
    if (prefetcher) {
        std::cout << "Prefetch Requests: " << prefetcher->getPrefetchRequests()
                  << ", Useful: " << prefetcher->getUsefulPrefetches()
                  << ", Accuracy: " << std::fixed << std::setprecision(2)
                  << (prefetcher->getAccuracy() * 100.0) << "%" << std::endl;
        
        // Calculate prefetch coverage if L1 exists
        if (!caches.empty()) {
            double coverage = prefetcher->getCoverage(caches[0]->getTotalMisses()) * 100.0;
            std::cout << "  Prefetch Coverage: " << std::fixed << std::setprecision(2)
                      << coverage << "%" << std::endl;
        }
    }
    
    // Print overall statistics
    double overallHitRate = 0.0;
    if (!caches.empty()) {
        overallHitRate = caches[0]->getHitRate();
    }
    
    std::cout << "Overall Hit Rate: " << std::fixed << std::setprecision(2)
              << (overallHitRate * 100.0) << "%" << std::endl;
    
    // Print AMAT
    std::cout << "AMAT: " << std::fixed << std::setprecision(2) << calculateAMAT() << " cycles" << std::endl;
}

double Simulator::calculateAMAT() const {
    if (caches.empty()) {
        return static_cast<double>(memoryLatency);
    }
    
    // Simplified AMAT calculation: AMAT = HitTime + MissRate * MissPenalty
    double l1HitRate = caches[0]->getHitRate();
    double l1MissRate = 1.0 - l1HitRate;
    
    // Base case: L1 hit time
    double amat = l1HitLatency;
    
    // Calculate miss penalty
    double missPenalty = 0.0;
    
    // Check victim cache first if it exists
    if (victimCache && victimCache->getHits() + victimCache->getMisses() > 0) {
        double victimHitRate = victimCache->getHitRate();
        double victimMissRate = 1.0 - victimHitRate;
        
        // Victim cache hit: just the victim cache access time
        missPenalty += victimHitRate * victimCacheHitLatency;
        
        // Victim cache miss: access time + next level penalty
        if (caches.size() > 1) {
            double l2HitRate = caches[1]->getHitRate();
            double l2MissRate = 1.0 - l2HitRate;
            
            double l2Penalty = l2HitLatency + l2MissRate * memoryLatency;
            missPenalty += victimMissRate * (victimCacheHitLatency + l2Penalty);
        } else {
            missPenalty += victimMissRate * (victimCacheHitLatency + memoryLatency);
        }
    } else if (caches.size() > 1) {
        // No victim cache, go directly to L2
        double l2HitRate = caches[1]->getHitRate();
        double l2MissRate = 1.0 - l2HitRate;
        
        missPenalty = l2HitLatency + l2MissRate * memoryLatency;
    } else {
        // No victim cache or L2, go directly to memory
        missPenalty = memoryLatency;
    }
    
    amat += l1MissRate * missPenalty;
    return amat;
}

void Simulator::printAccessResult(const AccessResult& result) const {
    std::cout << "[Ref " << result.refNumber << "] " 
              << result.operation << " 0x" << std::hex << result.address << std::dec;
    
    if (result.hit) {
        std::cout << " → " << result.hitLocation << " Hit";
        if (result.victimUsed) {
            std::cout << " (Victim Cache)";
        }
    } else {
        std::cout << " → " << result.hitLocation << " Miss";
        if (!result.missType.empty()) {
            std::cout << " (" << result.missType << ")";
        }
    }
    
    if (!result.prefetchAddresses.empty()) {
        std::cout << ", Prefetch: ";
        for (size_t i = 0; i < result.prefetchAddresses.size(); i++) {
            if (i > 0) std::cout << ", ";
            std::cout << "0x" << std::hex << result.prefetchAddresses[i] << std::dec;
        }
    }
    
    std::cout << std::endl;
}

void Simulator::printDetailedTrace() const {
    if (accessLog.empty()) {
        std::cout << "No detailed trace available. Use --trace or --verbose mode." << std::endl;
        return;
    }
    
    std::cout << "\n--- Detailed Access Trace ---" << std::endl;
    for (const auto& result : accessLog) {
        printAccessResult(result);
    }
}

void Simulator::printBenchmarkResults() const {
    std::cout << "\n--- Benchmark Results ---" << std::endl;
    
    // Print comprehensive statistics
    if (!caches.empty()) {
        std::cout << "L1 Cache Performance:" << std::endl;
        std::cout << "  Hit Rate: " << std::fixed << std::setprecision(2) 
                  << (caches[0]->getHitRate() * 100.0) << "%" << std::endl;
        std::cout << "  Miss Breakdown:" << std::endl;
        std::cout << "    Compulsory: " << caches[0]->getCompulsoryMisses() 
                  << " (" << std::fixed << std::setprecision(1)
                  << (static_cast<double>(caches[0]->getCompulsoryMisses()) / caches[0]->getTotalMisses() * 100.0) << "%)" << std::endl;
        std::cout << "    Conflict: " << caches[0]->getConflictMisses()
                  << " (" << std::fixed << std::setprecision(1)
                  << (static_cast<double>(caches[0]->getConflictMisses()) / caches[0]->getTotalMisses() * 100.0) << "%)" << std::endl;
        std::cout << "    Capacity: " << caches[0]->getCapacityMisses()
                  << " (" << std::fixed << std::setprecision(1)
                  << (static_cast<double>(caches[0]->getCapacityMisses()) / caches[0]->getTotalMisses() * 100.0) << "%)" << std::endl;
    }
    
    if (caches.size() > 1) {
        std::cout << "L2 Cache Performance:" << std::endl;
        std::cout << "  Hit Rate: " << std::fixed << std::setprecision(2) 
                  << (caches[1]->getHitRate() * 100.0) << "%" << std::endl;
    }
    
    if (victimCache) {
        std::cout << "Victim Cache Performance:" << std::endl;
        std::cout << "  Hit Rate: " << std::fixed << std::setprecision(2) 
                  << (victimCache->getHitRate() * 100.0) << "%" << std::endl;
        
        if (!caches.empty()) {
            double trafficReduction = static_cast<double>(victimCache->getHits()) / 
                                    (caches[0]->getTotalMisses() + victimCache->getHits()) * 100.0;
            std::cout << "  Memory Traffic Reduction: " << std::fixed << std::setprecision(2) 
                      << trafficReduction << "%" << std::endl;
        }
    }
    
    if (prefetcher) {
        std::cout << "Prefetcher Performance:" << std::endl;
        std::cout << "  Accuracy: " << std::fixed << std::setprecision(2) 
                  << (prefetcher->getAccuracy() * 100.0) << "%" << std::endl;
        
        if (!caches.empty()) {
            double coverage = prefetcher->getCoverage(caches[0]->getTotalMisses()) * 100.0;
            std::cout << "  Coverage: " << std::fixed << std::setprecision(2) 
                      << coverage << "%" << std::endl;
            
            // Calculate speedup factor (simplified)
            double baseAMAT = l1HitLatency + (1.0 - caches[0]->getHitRate()) * memoryLatency;
            double actualAMAT = calculateAMAT();
            double speedup = baseAMAT / actualAMAT;
            std::cout << "  Speedup Factor: " << std::fixed << std::setprecision(2) 
                      << speedup << "x" << std::endl;
        }
    }
    
    std::cout << "Overall AMAT: " << std::fixed << std::setprecision(2) 
              << calculateAMAT() << " cycles" << std::endl;
}

void Simulator::generateVisualization() const {
    // Generate CSV data file for visualization
    std::ofstream csvFile("cache_stats.csv");
    csvFile << "Metric,L1,L2,Victim,Overall\n";
    
    if (!caches.empty()) {
        csvFile << "Hit Rate," << (caches[0]->getHitRate() * 100.0);
        if (caches.size() > 1) {
            csvFile << "," << (caches[1]->getHitRate() * 100.0);
        } else {
            csvFile << ",0";
        }
        if (victimCache) {
            csvFile << "," << (victimCache->getHitRate() * 100.0);
        } else {
            csvFile << ",0";
        }
        csvFile << "," << (caches[0]->getHitRate() * 100.0) << "\n";
        
        // Miss type breakdown
        int totalMisses = caches[0]->getTotalMisses();
        if (totalMisses > 0) {
            csvFile << "Compulsory Miss %," << (static_cast<double>(caches[0]->getCompulsoryMisses()) / totalMisses * 100.0) << ",0,0,0\n";
            csvFile << "Conflict Miss %," << (static_cast<double>(caches[0]->getConflictMisses()) / totalMisses * 100.0) << ",0,0,0\n";
            csvFile << "Capacity Miss %," << (static_cast<double>(caches[0]->getCapacityMisses()) / totalMisses * 100.0) << ",0,0,0\n";
        }
    }
    
    if (prefetcher) {
        csvFile << "Prefetch Accuracy," << (prefetcher->getAccuracy() * 100.0) << ",0,0,0\n";
        if (!caches.empty()) {
            csvFile << "Prefetch Coverage," << (prefetcher->getCoverage(caches[0]->getTotalMisses()) * 100.0) << ",0,0,0\n";
        }
    }
    
    csvFile << "AMAT," << calculateAMAT() << ",0,0,0\n";
    csvFile.close();
    
    // Generate Python visualization script
    std::ofstream pyFile("visualize_cache.py");
    pyFile << R"(#!/usr/bin/env python3
import matplotlib.pyplot as plt
import pandas as pd
import numpy as np

# Read data
df = pd.read_csv('cache_stats.csv')

# Create figure with subplots
fig, ((ax1, ax2), (ax3, ax4)) = plt.subplots(2, 2, figsize=(15, 12))
fig.suptitle('Cache Simulator Performance Analysis', fontsize=16)

# 1. Hit Rate Comparison
hit_rates = df[df['Metric'] == 'Hit Rate'].iloc[0, 1:5].values
cache_types = ['L1', 'L2', 'Victim', 'Overall']
colors = ['#FF6B6B', '#4ECDC4', '#45B7D1', '#96CEB4']

bars1 = ax1.bar(cache_types, hit_rates, color=colors)
ax1.set_title('Hit Rate Comparison')
ax1.set_ylabel('Hit Rate (%)')
ax1.set_ylim(0, 100)
for bar, rate in zip(bars1, hit_rates):
    if rate > 0:
        ax1.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1, 
                f'{rate:.1f}%', ha='center', va='bottom')

# 2. Miss Type Breakdown (Stacked Bar)
miss_types = ['Compulsory Miss %', 'Conflict Miss %', 'Capacity Miss %']
miss_data = []
for miss_type in miss_types:
    row = df[df['Metric'] == miss_type]
    if not row.empty:
        miss_data.append(row.iloc[0, 1])
    else:
        miss_data.append(0)

if sum(miss_data) > 0:
    ax2.pie(miss_data, labels=['Compulsory', 'Conflict', 'Capacity'], 
            autopct='%1.1f%%', colors=['#FFD93D', '#FF6B6B', '#6BCF7F'])
    ax2.set_title('L1 Miss Type Breakdown')
else:
    ax2.text(0.5, 0.5, 'No Miss Data', ha='center', va='center', transform=ax2.transAxes)
    ax2.set_title('L1 Miss Type Breakdown')

# 3. Prefetcher Performance
prefetch_metrics = ['Prefetch Accuracy', 'Prefetch Coverage']
prefetch_values = []
for metric in prefetch_metrics:
    row = df[df['Metric'] == metric]
    if not row.empty:
        prefetch_values.append(row.iloc[0, 1])
    else:
        prefetch_values.append(0)

if sum(prefetch_values) > 0:
    bars3 = ax3.bar(prefetch_metrics, prefetch_values, color=['#FF9F43', '#10AC84'])
    ax3.set_title('Prefetcher Performance')
    ax3.set_ylabel('Percentage (%)')
    ax3.set_ylim(0, 100)
    for bar, val in zip(bars3, prefetch_values):
        if val > 0:
            ax3.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1, 
                    f'{val:.1f}%', ha='center', va='bottom')
else:
    ax3.text(0.5, 0.5, 'No Prefetch Data', ha='center', va='center', transform=ax3.transAxes)
    ax3.set_title('Prefetcher Performance')

# 4. AMAT Display
amat_row = df[df['Metric'] == 'AMAT']
if not amat_row.empty:
    amat_value = amat_row.iloc[0, 1]
    ax4.bar(['AMAT'], [amat_value], color='#E17055')
    ax4.set_title('Average Memory Access Time')
    ax4.set_ylabel('Cycles')
    ax4.text(0, amat_value + amat_value*0.05, f'{amat_value:.2f}', 
             ha='center', va='bottom', fontsize=12, fontweight='bold')
else:
    ax4.text(0.5, 0.5, 'No AMAT Data', ha='center', va='center', transform=ax4.transAxes)
    ax4.set_title('Average Memory Access Time')

plt.tight_layout()
plt.savefig('cache_performance.png', dpi=300, bbox_inches='tight')
plt.savefig('cache_performance.pdf', bbox_inches='tight')
print("Visualization saved as cache_performance.png and cache_performance.pdf")
plt.show()
)";
    pyFile.close();
    
    std::cout << "Visualization files generated:" << std::endl;
    std::cout << "  - cache_stats.csv (data file)" << std::endl;
    std::cout << "  - visualize_cache.py (Python script)" << std::endl;
    std::cout << "Run: python visualize_cache.py to generate plots" << std::endl;
}

void Simulator::runBenchmarkSuite(const std::string& traceFile) {
    std::cout << "\n=== Running Benchmark Suite ===" << std::endl;
    
    // Store original configuration
    auto originalCaches = std::move(caches);
    auto originalVictim = std::move(victimCache);
    auto originalPrefetcher = std::move(prefetcher);
    
    // Test different cache sizes
    std::vector<int> cacheSizes = {8, 16, 32, 64, 128};
    std::vector<ReplacementPolicy> policies = {ReplacementPolicy::LRU, ReplacementPolicy::NRU, ReplacementPolicy::FIFO};
    
    std::cout << "\n--- Cache Size Analysis ---" << std::endl;
    std::cout << "Size(KB)\tHit Rate\tAMAT\tConflict%\tCapacity%" << std::endl;
    
    for (int size : cacheSizes) {
        // Reset simulator
        caches.clear();
        victimCache.reset();
        prefetcher.reset();
        
        // Configure with new size
        configureCache(1, size * 1024, 64, 4, ReplacementPolicy::LRU, 
                      WritePolicy::WRITE_BACK, InclusionPolicy::NON_INCLUSIVE);
        configureCache(2, 256 * 1024, 64, 8, ReplacementPolicy::LRU, 
                      WritePolicy::WRITE_BACK, InclusionPolicy::INCLUSIVE);
        configureVictimCache(8, 64);
        configurePrefetcher(PrefetcherType::ADAPTIVE, 2, 64);
        
        // Reset stats and run simulation
        for (auto& cache : caches) {
            cache->resetStats();
        }
        if (victimCache) victimCache->resetStats();
        if (prefetcher) prefetcher->resetStats();
        totalAccesses = 0;
        
        runSimulation(traceFile);
        
        // Print results
        double hitRate = caches[0]->getHitRate() * 100.0;
        double amat = calculateAMAT();
        double conflictPct = static_cast<double>(caches[0]->getConflictMisses()) / caches[0]->getTotalMisses() * 100.0;
        double capacityPct = static_cast<double>(caches[0]->getCapacityMisses()) / caches[0]->getTotalMisses() * 100.0;
        
        std::cout << size << "\t\t" << std::fixed << std::setprecision(1) << hitRate << "%\t\t"
                  << std::setprecision(2) << amat << "\t" << std::setprecision(1) 
                  << conflictPct << "%\t\t" << capacityPct << "%" << std::endl;
    }
    
    std::cout << "\n--- Replacement Policy Analysis ---" << std::endl;
    std::cout << "Policy\t\tHit Rate\tAMAT\tEvictions" << std::endl;
    
    for (auto policy : policies) {
        // Reset simulator
        caches.clear();
        victimCache.reset();
        prefetcher.reset();
        
        // Configure with new policy
        configureCache(1, 32 * 1024, 64, 4, policy, 
                      WritePolicy::WRITE_BACK, InclusionPolicy::NON_INCLUSIVE);
        configureCache(2, 256 * 1024, 64, 8, policy, 
                      WritePolicy::WRITE_BACK, InclusionPolicy::INCLUSIVE);
        configureVictimCache(8, 64);
        configurePrefetcher(PrefetcherType::ADAPTIVE, 2, 64);
        
        // Reset stats and run simulation
        for (auto& cache : caches) {
            cache->resetStats();
        }
        if (victimCache) victimCache->resetStats();
        if (prefetcher) prefetcher->resetStats();
        totalAccesses = 0;
        
        runSimulation(traceFile);
        
        // Print results
        std::string policyName;
        switch (policy) {
            case ReplacementPolicy::LRU: policyName = "LRU"; break;
            case ReplacementPolicy::NRU: policyName = "NRU"; break;
            case ReplacementPolicy::FIFO: policyName = "FIFO"; break;
            default: policyName = "Unknown"; break;
        }
        
        double hitRate = caches[0]->getHitRate() * 100.0;
        double amat = calculateAMAT();
        int evictions = caches[0]->getEvictions();
        
        std::cout << policyName << "\t\t" << std::fixed << std::setprecision(1) << hitRate << "%\t\t"
                  << std::setprecision(2) << amat << "\t" << evictions << std::endl;
    }
    
    // Restore original configuration
    caches = std::move(originalCaches);
    victimCache = std::move(originalVictim);
    prefetcher = std::move(originalPrefetcher);
}