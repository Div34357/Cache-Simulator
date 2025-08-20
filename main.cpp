#include "Simulator.h"
#include <iostream>
#include <string>
#include <cstring>

void printUsage(const char* progName) {
    std::cout << "Usage: " << progName << " <trace_file> [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "Cache Configuration:" << std::endl;
    std::cout << "  --l1-size <size>      L1 cache size in KB (default: 32)" << std::endl;
    std::cout << "  --l1-assoc <assoc>    L1 associativity (default: 4)" << std::endl;
    std::cout << "  --l2-size <size>      L2 cache size in KB (default: 256)" << std::endl;
    std::cout << "  --l2-assoc <assoc>    L2 associativity (default: 8)" << std::endl;
    std::cout << "  --block-size <size>   Block size in bytes (default: 64)" << std::endl;
    std::cout << "  --victim-size <size>  Victim cache entries (default: 8)" << std::endl;
    std::cout << "  --prefetch-degree <n> Prefetch degree (default: 2)" << std::endl;
    std::cout << "  --replacement <policy> Replacement policy: LRU, FIFO, RANDOM, PLRU, NRU (default: LRU)" << std::endl;
    std::cout << "Logging and Analysis:" << std::endl;
    std::cout << "  --summary             Only summary statistics (default)" << std::endl;
    std::cout << "  --trace               Per-reference detailed logging" << std::endl;
    std::cout << "  --verbose             Maximum detail logging" << std::endl;
    std::cout << "  --benchmark           Run benchmark suite with multiple configurations" << std::endl;
    std::cout << "  --visualize           Generate visualization plots (requires Python/matplotlib)" << std::endl;
    std::cout << "  --debug               Enable debug mode" << std::endl;
    std::cout << "  --help                Show this help message" << std::endl;
    std::cout << std::endl;
    std::cout << "Examples:" << std::endl;
    std::cout << "  " << progName << " trace.txt --trace                    # Detailed per-reference logging" << std::endl;
    std::cout << "  " << progName << " trace.txt --benchmark --visualize    # Full analysis with plots" << std::endl;
    std::cout << "  " << progName << " trace.txt --l1-size 16 --replacement NRU  # Custom configuration" << std::endl;
}

ReplacementPolicy parseReplacementPolicy(const std::string& policy) {
    if (policy == "LRU") return ReplacementPolicy::LRU;
    if (policy == "FIFO") return ReplacementPolicy::FIFO;
    if (policy == "RANDOM") return ReplacementPolicy::RANDOM;
    if (policy == "PLRU") return ReplacementPolicy::PLRU;
    if (policy == "NRU") return ReplacementPolicy::NRU;
    std::cerr << "Warning: Unknown replacement policy '" << policy << "', using LRU" << std::endl;
    return ReplacementPolicy::LRU;
}

int main(int argc, char* argv[]) {
    // Default configuration
    std::string traceFile;
    int l1Size = 32;        // KB
    int l1Assoc = 4;
    int l2Size = 256;       // KB
    int l2Assoc = 8;
    int blockSize = 64;     // bytes
    int victimSize = 8;     // entries
    int prefetchDegree = 2;
    ReplacementPolicy replPolicy = ReplacementPolicy::LRU;
    bool debugMode = false;
    LoggingMode loggingMode = LoggingMode::SUMMARY;
    bool enableVisualization = false;
    bool enableBenchmark = false;
    
    // Parse command line arguments
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    traceFile = argv[1];
    
    // Check for help first
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "--debug") == 0) {
            debugMode = true;
        } else if (strcmp(argv[i], "--summary") == 0) {
            loggingMode = LoggingMode::SUMMARY;
        } else if (strcmp(argv[i], "--trace") == 0) {
            loggingMode = LoggingMode::TRACE;
        } else if (strcmp(argv[i], "--verbose") == 0) {
            loggingMode = LoggingMode::VERBOSE;
        } else if (strcmp(argv[i], "--benchmark") == 0) {
            enableBenchmark = true;
        } else if (strcmp(argv[i], "--visualize") == 0) {
            enableVisualization = true;
        } else if (strcmp(argv[i], "--l1-size") == 0 && i + 1 < argc) {
            l1Size = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--l1-assoc") == 0 && i + 1 < argc) {
            l1Assoc = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--l2-size") == 0 && i + 1 < argc) {
            l2Size = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--l2-assoc") == 0 && i + 1 < argc) {
            l2Assoc = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--block-size") == 0 && i + 1 < argc) {
            blockSize = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--victim-size") == 0 && i + 1 < argc) {
            victimSize = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--prefetch-degree") == 0 && i + 1 < argc) {
            prefetchDegree = std::stoi(argv[++i]);
        } else if (strcmp(argv[i], "--replacement") == 0 && i + 1 < argc) {
            replPolicy = parseReplacementPolicy(argv[++i]);
        } else {
            std::cerr << "Warning: Unknown option " << argv[i] << std::endl;
        }
    }
    
    // Enable debug mode if requested
    if (debugMode) {
        Cache::setDebugMode(true);
        std::cout << "Debug mode enabled" << std::endl;
    }
    
    // Create and configure the simulator
    Simulator simulator;
    
    // Configure logging and analysis modes
    simulator.setLoggingMode(loggingMode);
    simulator.enableVisualizationMode(enableVisualization);
    simulator.enableBenchmarkMode(enableBenchmark);
    
    // Configure L1 cache
    simulator.configureCache(1, l1Size * 1024, blockSize, l1Assoc, replPolicy, 
                            WritePolicy::WRITE_BACK, InclusionPolicy::NON_INCLUSIVE);
    
    // Configure L2 cache
    simulator.configureCache(2, l2Size * 1024, blockSize, l2Assoc, replPolicy, 
                            WritePolicy::WRITE_BACK, InclusionPolicy::INCLUSIVE);
    
    // Configure victim cache (only if size > 0)
    if (victimSize > 0) {
        simulator.configureVictimCache(victimSize, blockSize);
    }
    
    // Configure prefetcher (adaptive prefetcher)
    simulator.configurePrefetcher(PrefetcherType::ADAPTIVE, prefetchDegree, blockSize);
    
    // Configure latencies (L1: 1 cycle, L2: 10 cycles, L3: 30 cycles, Memory: 100 cycles, 
    // Victim cache: 2 cycles, Write buffer: 5 cycles)
    simulator.configureLatencies(1, 10, 30, 100, 2, 5);
    
    // Print configuration
    if (loggingMode == LoggingMode::SUMMARY || enableBenchmark) {
        std::cout << "Configuration:" << std::endl;
        std::cout << "  L1: " << l1Size << "KB, " << l1Assoc << "-way" << std::endl;
        std::cout << "  L2: " << l2Size << "KB, " << l2Assoc << "-way" << std::endl;
        std::cout << "  Block size: " << blockSize << " bytes" << std::endl;
        std::cout << "  Victim cache: " << victimSize << " entries" << std::endl;
        std::cout << "  Prefetch degree: " << prefetchDegree << std::endl;
        std::cout << "  Logging mode: ";
        switch (loggingMode) {
            case LoggingMode::SUMMARY: std::cout << "Summary"; break;
            case LoggingMode::TRACE: std::cout << "Trace"; break;
            case LoggingMode::VERBOSE: std::cout << "Verbose"; break;
        }
        std::cout << std::endl << std::endl;
    }
    
    // Run benchmark suite if requested
    if (enableBenchmark) {
        simulator.runBenchmarkSuite(traceFile);
        return 0;
    }
    
    // Run the simulation
    simulator.runSimulation(traceFile);
    
    // Print results based on mode
    if (loggingMode == LoggingMode::SUMMARY) {
        simulator.printResults();
        simulator.printBenchmarkResults();
    } else {
        simulator.printResults();
        simulator.printDetailedTrace();
    }
    
    // Generate visualization if requested
    if (enableVisualization) {
        simulator.generateVisualization();
    }
    
    return 0;
}