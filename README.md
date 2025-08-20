# Cache Simulator

A C++ cache simulator with logging, visualization, and benchmarking capabilities. Implements a multi-level cache hierarchy with victim cache, prefetcher, and detailed performance analysis.

## 🚀 Quick Start

### Compilation
```bash
g++ *.cpp -o cache_sim
```

### Basic Usage
```bash
./cache_sim test_trace.txt                    # Default summary mode
./cache_sim test_trace.txt --trace            # Detailed per-reference logging
./cache_sim test_trace.txt --benchmark        # Comprehensive benchmark suite
./cache_sim test_trace.txt --visualize        # Generate visualization plots
```

## 📊 Features

### Cache Hierarchy
- **L1 and L2 caches** with configurable size, associativity, and replacement policies
- **Victim cache** to reduce conflict misses from L1
- **Adaptive prefetcher** with stream, stride, and hybrid algorithms
- **Multiple replacement policies**: LRU, FIFO, RANDOM, PLRU, NRU

### Enhanced Analysis Capabilities
- **Per-reference detailed logging** with hit/miss tracking and prefetch information
- **Comprehensive benchmark suite** testing multiple configurations automatically
- **Automatic visualization generation** with Python/matplotlib integration
- **Miss classification**: Compulsory, Conflict, and Capacity misses
- **Advanced metrics**: AMAT, speedup factors, traffic reduction percentages

### Performance Metrics
- **Hit/Miss rates** for each cache level with detailed breakdowns
- **Victim cache effectiveness**: Miss reduction and conflict miss reduction percentages
- **Prefetcher evaluation**: Accuracy, coverage, and timeliness analysis
- **Memory traffic analysis**: Traffic reduction and bandwidth optimization
- **AMAT calculation**: Average Memory Access Time with realistic latency modeling

## 🎯 Usage Examples

### 1. Basic Performance Analysis
```bash
# Default configuration summary
./cache_sim test_trace.txt

# Output:
Configuration:
  L1: 32KB, 4-way
  L2: 256KB, 8-way
  Block size: 64 bytes
  Victim cache: 8 entries
  Prefetch degree: 2

--- Cache Simulation Results ---
L1 Hits: 21, Misses: 29, Hit Rate: 42.00%
  Miss Classification: Compulsory: 29, Conflict: 0, Capacity: 0
L2 Hits: 1, Misses: 28, Hit Rate: 3.45%
Victim Cache Hits: 0, Misses: 29, Hit Rate: 0.00%
Prefetch Requests: 33, Useful: 15, Accuracy: 45.45%
  Prefetch Coverage: 51.72%
Overall Hit Rate: 42.00%
AMAT: 63.96 cycles
```

### 2. Detailed Per-Reference Logging
```bash
# Trace mode with detailed logging
./cache_sim test_trace.txt --trace

# Output:
[Ref 1] R 0x1000 → Memory Miss (Compulsory)
[Ref 2] R 0x1040 → Memory Miss (Compulsory)
[Ref 3] R 0x1080 → Memory Miss (Compulsory), Prefetch: 0x10c0, 0x1100
[Ref 4] R 0x10c0 → L1 Hit, Prefetch: 0x1100, 0x1140
[Ref 5] R 0x1100 → L1 Hit, Prefetch: 0x1140, 0x1180
[Ref 6] W 0x2000 → L2 Miss (Compulsory)
```

### 3. Comprehensive Benchmark Suite
```bash
#  benchmark analysis
./cache_sim test_trace.txt --benchmark

# Output:
=== Running Benchmark Suite ===

--- Cache Size Analysis ---
Size(KB)    Hit Rate    AMAT    Conflict%    Capacity%
8           38.0%       64.04   6.5%         0.0%
16          36.0%       64.28   6.2%         0.0%
32          34.0%       62.92   0.0%         0.0%
64          40.0%       66.20   0.0%         0.0%
128         34.0%       70.92   0.0%         0.0%

--- Replacement Policy Analysis ---
Policy      Hit Rate    AMAT    Evictions
LRU         44.0%       63.72   5
NRU         40.0%       66.20   4
FIFO        42.0%       63.96   6
```

### 4. Visualization Generation
```bash
# Generate visualization files
./cache_sim test_trace.txt --visualize

# Creates:
# - cache_stats.csv (data file)
# - visualize_cache.py (Python script)

# Generate plots (requires Python/matplotlib)
python visualize_cache.py
```

## 🔧 Command Line Options

### Cache Configuration
```bash
--l1-size <size>      L1 cache size in KB (default: 32)
--l1-assoc <assoc>    L1 associativity (default: 4)
--l2-size <size>      L2 cache size in KB (default: 256)
--l2-assoc <assoc>    L2 associativity (default: 8)
--block-size <size>   Block size in bytes (default: 64)
--victim-size <size>  Victim cache entries (default: 8, 0 to disable)
--prefetch-degree <n> Prefetch degree (default: 2)
--replacement <policy> Replacement policy: LRU, FIFO, RANDOM, PLRU, NRU
```

### Logging and Analysis
```bash
--summary             Only summary statistics (default)
--trace               Per-reference detailed logging
--verbose             Maximum detail logging
--benchmark           Run benchmark suite with multiple configurations
--visualize           Generate visualization plots
--debug               Enable debug mode
--help                Show help message
```

### Configuration Examples
```bash
# Small cache with conflict analysis
./cache_sim test_trace.txt --l1-size 4 --victim-size 16

# Compare replacement policies
./cache_sim test_trace.txt --replacement NRU --benchmark

# Aggressive prefetching analysis
./cache_sim test_trace.txt --prefetch-degree 4 --trace

# No victim cache comparison
./cache_sim test_trace.txt --victim-size 0
```

## 📈 Results Analysis

### Sample Results Interpretation

#### 1. Cache Size Impact
From benchmark results, we observe:
- **8KB L1**: 38.0% hit rate, 6.5% conflict misses
- **32KB L1**: 34.0% hit rate, 0% conflict misses
- **64KB L1**: 40.0% hit rate, optimal for this workload

**Analysis**: Larger caches don't always improve performance due to prefetcher effectiveness and access patterns.

#### 2. Replacement Policy Comparison
- **LRU**: 44.0% hit rate, 63.72 cycles AMAT (best overall)
- **NRU**: 40.0% hit rate, 66.20 cycles AMAT
- **FIFO**: 42.0% hit rate, 63.96 cycles AMAT

**Analysis**: LRU performs best for this workload due to temporal locality.

#### 3. Victim Cache Effectiveness
With 4KB L1 + 16-entry victim cache:
- **Miss Reduction**: 6.45%
- **Conflict Miss Reduction**: 100%
- **Memory Traffic Reduction**: 6.06%

**Analysis**: Victim cache effectively captures conflict misses from small L1 cache.

#### 4. Prefetcher Performance
- **Accuracy**: 45.45% (good for sequential workloads)
- **Coverage**: 51.72% (covers half of all misses)
- **Speedup Factor**: 0.92x (slight overhead due to memory traffic)

**Analysis**: Prefetcher is effective but adds some overhead for this workload.

## 🏗️ Architecture

### Core Components

#### Cache Class
- Set-associative cache with configurable replacement policies
- Proper hit/miss tracking and statistics collection
- Support for write-back, write-through, and no-write-allocate policies
- Debug support for detailed operation tracing

#### VictimCache Class
- Fully associative cache to reduce L1 conflict misses
- LRU replacement policy with proper integration
- Tracks effectiveness metrics and miss reduction

#### Prefetcher Class
- Adaptive prefetching with stream and stride detection
- Accuracy and coverage tracking
- Smart prefetch filtering to avoid redundant requests

#### Simulator Class
- Orchestrates entire cache hierarchy
- Processes memory traces and collects comprehensive statistics
- Supports multiple analysis modes and visualization generation

## 📋 Trace File Format

Memory trace files should contain one access per line:
```
R 0x1000    # Read from address 0x1000
W 0x2000    # Write to address 0x2000
R 0x1040    # Read from address 0x1040
W 0x2040    # Write to address 0x2040
```

## 🧪 Testing and Validation

### Provided Test Files
- **`trace.txt`**: Basic test trace with simple patterns
- **`test_trace.txt`**: Comprehensive test with various access patterns

### Running Tests
```bash
# Basic functionality test
./cache_sim test_trace.txt

# Comprehensive test suite
./demo_enhanced_features.ps1    # Windows PowerShell

# Manual testing
./cache_sim test_trace.txt --benchmark --visualize
```

### Expected Results
The simulator has been validated with various workloads and configurations:
- ✅ Accurate miss classification (compulsory/conflict/capacity)
- ✅ Proper victim cache integration and effectiveness tracking
- ✅ Realistic prefetcher behavior with accuracy/coverage metrics
- ✅ Correct AMAT calculations with multi-level latencies


## 🚀 Advanced Usage

### Research Workflow
```bash
# 1. Basic performance analysis
./cache_sim workload.txt

# 2. Detailed behavior analysis
./cache_sim workload.txt --trace > detailed_log.txt

# 3. Configuration space exploration
./cache_sim workload.txt --benchmark

# 4. Visualization and reporting
./cache_sim workload.txt --visualize
python visualize_cache.py
```

### Performance Optimization
```bash
# Find optimal L1 size
for size in 4 8 16 32 64; do
    echo "L1 Size: ${size}KB"
    ./cache_sim workload.txt --l1-size $size | grep "AMAT"
done

# Compare victim cache effectiveness
./cache_sim workload.txt --victim-size 0    # Without
./cache_sim workload.txt --victim-size 16   # With large victim cache
```

## 📊 Visualization

The simulator generates comprehensive visualizations including:
- **Hit Rate Comparison**: Bar chart comparing L1, L2, Victim, and Overall hit rates
- **Miss Type Breakdown**: Pie chart showing Compulsory/Conflict/Capacity miss distribution
- **Prefetcher Performance**: Bar chart showing accuracy and coverage metrics
- **AMAT Analysis**: Performance metric visualization

### Requirements for Visualization
```bash
pip install matplotlib pandas numpy
python visualize_cache.py
```

## 🎯 Use Cases

### Educational
- Teaching cache concepts with visual feedback
- Comparing different cache architectures and policies
- Understanding the impact of cache parameters on performance

### Research
- Exploring new cache configurations and policies
- Analyzing workload characteristics and memory access patterns
- Validating cache design decisions with realistic simulations

### Industry
- Optimizing cache configurations for specific applications
- Evaluating the effectiveness of cache enhancements
- Performance analysis and bottleneck identification

## 🔮 Future Enhancements

- **L3 cache support** for three-level hierarchies
- **Multi-core simulation** with cache coherence protocols
- **GUI interface** for interactive cache design exploration
- **Workload generation tools** for synthetic trace creation

## 📝 Requirements

- **Compiler**: GCC with C++11 support or later
- **Platform**: Windows, Linux, macOS
- **Dependencies**: None for core functionality
- **Optional**: Python 3.x with matplotlib/pandas for visualization

## 🤝 Contributing

The simulator is designed to be easily extensible. Key areas for contribution:
- New replacement policies
- Advanced prefetcher algorithms
- Additional cache architectures
- Performance optimizations
- Enhanced visualization features

---

**Note**: This enhanced cache simulator provides research-grade accuracy with educational-friendly features, making it suitable for both academic study and practical cache architecture exploration.