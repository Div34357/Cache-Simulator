#ifndef SIMULATOR_H
#define SIMULATOR_H

#include "Cache.h"
#include "VictimCache.h"
#include "Prefetcher.h"
#include <string>
#include <vector>
#include <memory>

// Enum for logging modes
enum class LoggingMode {
    SUMMARY,    // Only summary statistics (default)
    TRACE,      // Per-reference detailed logging
    VERBOSE     // Maximum detail logging
};

// Structure to store per-reference results
struct AccessResult {
    int refNumber;
    char operation;
    uint64_t address;
    bool hit;
    std::string hitLocation;  // L1, L2, Victim, Memory
    std::string missType;     // Compulsory, Conflict, Capacity
    bool victimUsed;
    bool prefetchHit;
    std::vector<uint64_t> prefetchAddresses;
};

class Simulator {
private:
    // Cache hierarchy
    std::vector<std::unique_ptr<Cache>> caches;  // L1, L2, L3 (optional)
    std::unique_ptr<VictimCache> victimCache;    // Victim cache
    std::unique_ptr<Prefetcher> prefetcher;      // Prefetcher
    
    // Memory latency parameters (in cycles)
    int l1HitLatency;
    int l2HitLatency;
    int l3HitLatency;
    int memoryLatency;
    int victimCacheHitLatency;
    int writeBufferLatency;
    
    // Statistics
    long long totalAccesses;
    long long totalCycles;
    
    // Logging and visualization
    LoggingMode loggingMode;
    std::vector<AccessResult> accessLog;
    bool enableVisualization;
    bool enableBenchmark;
    
public:
    Simulator();
    
    // Configure the simulator
    void configureCache(int level, int size, int blockSize, int associativity,
                        ReplacementPolicy replPolicy, WritePolicy writePolicy,
                        InclusionPolicy inclPolicy = InclusionPolicy::NON_INCLUSIVE);
    void configureVictimCache(int size, int blockSize);
    void configurePrefetcher(PrefetcherType type, int degree, int blockSize);
    void configureLatencies(int l1Latency, int l2Latency, int l3Latency, int memLatency,
                           int victimLatency = 2, int writeBufferLat = 5);
    
    // Configure logging and visualization
    void setLoggingMode(LoggingMode mode) { loggingMode = mode; }
    void enableVisualizationMode(bool enable) { enableVisualization = enable; }
    void enableBenchmarkMode(bool enable) { enableBenchmark = enable; }
    
    // Process a memory access
    void processAccess(char type, uint64_t address);
    
    // Run the simulation on a trace file
    void runSimulation(const std::string& traceFile);
    
    // Print simulation results
    void printResults() const;
    void printDetailedTrace() const;
    void printBenchmarkResults() const;
    
    // Calculate Average Memory Access Time (AMAT)
    double calculateAMAT() const;
    
    // Visualization and benchmarking
    void generateVisualization() const;
    void runBenchmarkSuite(const std::string& traceFile);
    
    // Get statistics for external analysis
    const std::vector<AccessResult>& getAccessLog() const { return accessLog; }
    
private:
    // Helper methods
    void printAccessResult(const AccessResult& result) const;
};

#endif // SIMULATOR_H