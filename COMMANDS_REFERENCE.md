# Cache Simulator - Complete Commands Reference

## 🚀 **Quick Start**

### Compilation
```bash
g++ *.cpp -o cache_sim
```

### Basic Usage
```bash
./cache_sim trace.txt                    # Default summary mode
./cache_sim trace.txt --help             # Show help
```

## 📋 **1. Per-Reference Detailed Logging**

### Trace Mode Commands
```bash
# Detailed per-reference logging
./cache_sim trace.txt --trace

# Show first 20 references only (Linux/Mac)
./cache_sim trace.txt --trace | head -20

# Show first 20 references only (Windows PowerShell)
./cache_sim trace.txt --trace | Select-Object -First 20

# Save trace to file
./cache_sim trace.txt --trace > detailed_trace.txt

# Verbose mode (same as trace currently)
./cache_sim trace.txt --verbose
```

### Example Output
```
[Ref 1] R 0x1000 → Memory Miss (Compulsory)
[Ref 2] R 0x1040 → Memory Miss (Compulsory)
[Ref 3] R 0x1080 → Memory Miss (Compulsory), Prefetch: 0x10c0, 0x1100
[Ref 4] R 0x10c0 → L1 Hit, Prefetch: 0x1100, 0x1140
[Ref 5] W 0x2000 → L2 Miss (Compulsory)
[Ref 6] R 0x1000 → Victim Hit (Victim Cache)
```

## 📊 **2. Summary Statistics**

### Basic Summary
```bash
# Default summary mode
./cache_sim trace.txt

# Explicit summary mode
./cache_sim trace.txt --summary
```

### Enhanced Summary with Benchmarks
```bash
# Summary with detailed benchmark metrics
./cache_sim trace.txt --summary
```

## 🏆 **3. Benchmark Suite**

### Full Benchmark Analysis
```bash
# Run comprehensive benchmark suite
./cache_sim trace.txt --benchmark

# Benchmark with custom base configuration
./cache_sim trace.txt --benchmark --l1-size 16 --replacement NRU
```

### Benchmark Output
```
--- Cache Size Analysis ---
Size(KB)    Hit Rate    AMAT    Conflict%   
8           38.0%       64.04   6.5%         
16          36.0%       64.28   6.2%         
32          34.0%       62.92   0.0%        

--- Replacement Policy Analysis ---
Policy      Hit Rate    AMAT    Evictions
LRU         44.0%       63.72   5
NRU         40.0%       66.20   4
FIFO        42.0%       63.96   6
```

## 📈 **4. Visualization**

### Generate Visualization Files
```bash
# Generate CSV data and Python script
./cache_sim trace.txt --visualize

# Generate with custom configuration
./cache_sim trace.txt --visualize --l1-size 16 --victim-size 16
```

### Create Plots (Requires Python)
```bash
# Install required packages (if needed)
pip install matplotlib pandas

# Generate plots
python visualize_cache.py
```

### Generated Files
- `cache_stats.csv` - Data file with all metrics
- `visualize_cache.py` - Python visualization script
- `cache_performance.png` - Generated plot (after running Python script)
- `cache_performance.pdf` - PDF version of plot

## ⚙️ **5. Cache Configuration**

### Cache Size Configuration
```bash
# Small L1 cache
./cache_sim trace.txt --l1-size 8

# Large L1 cache
./cache_sim trace.txt --l1-size 64

# Custom L1 and L2 sizes
./cache_sim trace.txt --l1-size 16 --l2-size 128
```

### Associativity Configuration
```bash
# Direct-mapped L1
./cache_sim trace.txt --l1-assoc 1

# Highly associative L1
./cache_sim trace.txt --l1-assoc 8

# Custom associativity for both levels
./cache_sim trace.txt --l1-assoc 2 --l2-assoc 16
```

### Block Size Configuration
```bash
# Small block size
./cache_sim trace.txt --block-size 32

# Large block size
./cache_sim trace.txt --block-size 128
```

### Victim Cache Configuration
```bash
# No victim cache
./cache_sim trace.txt --victim-size 0

# Small victim cache
./cache_sim trace.txt --victim-size 4

# Large victim cache
./cache_sim trace.txt --victim-size 16
```

### Prefetcher Configuration
```bash
# Conservative prefetching
./cache_sim trace.txt --prefetch-degree 1

# Aggressive prefetching
./cache_sim trace.txt --prefetch-degree 4

# No prefetching (degree 0)
./cache_sim trace.txt --prefetch-degree 0
```

## 🔄 **6. Replacement Policies**

### Policy Comparison
```bash
# LRU (Least Recently Used)
./cache_sim trace.txt --replacement LRU

# NRU (Not Recently Used)
./cache_sim trace.txt --replacement NRU

# FIFO (First In, First Out)
./cache_sim trace.txt --replacement FIFO

# PLRU (Pseudo-LRU)
./cache_sim trace.txt --replacement PLRU

# Random replacement
./cache_sim trace.txt --replacement RANDOM
```

### Policy Analysis Script
```bash
# Compare all policies (Linux/Mac)
for policy in LRU NRU FIFO PLRU RANDOM; do
    echo "Testing $policy:"
    ./cache_sim trace.txt --replacement $policy | grep "Hit Rate\|AMAT"
done
```

## 🔍 **7. Debug Mode**

### Debug Commands
```bash
# Enable debug mode with summary
./cache_sim trace.txt --debug

# Debug mode with trace
./cache_sim trace.txt --debug --trace

# Debug with custom configuration
./cache_sim trace.txt --debug --l1-size 8 --trace
```

## 🎯 **8. Combined Analysis**

### Comprehensive Analysis
```bash
# Full analysis with all features
./cache_sim trace.txt --benchmark --visualize

# Custom configuration with full analysis
./cache_sim trace.txt --l1-size 16 --replacement NRU --benchmark --visualize

# Trace analysis with visualization
./cache_sim trace.txt --trace --visualize > trace_output.txt
```

### Research Workflow
```bash
# 1. Basic performance check
./cache_sim trace.txt

# 2. Detailed trace analysis
./cache_sim trace.txt --trace | head -50

# 3. Comprehensive benchmark
./cache_sim trace.txt --benchmark

# 4. Generate visualizations
./cache_sim trace.txt --visualize
python visualize_cache.py

# 5. Custom configuration testing
./cache_sim trace.txt --l1-size 8 --victim-size 16 --prefetch-degree 4 --trace
```

## 📝 **9. Output Redirection**

### Save Results
```bash
# Save summary to file
./cache_sim trace.txt > results.txt

# Save trace to file
./cache_sim trace.txt --trace > trace_log.txt

# Save benchmark results
./cache_sim trace.txt --benchmark > benchmark_results.txt

# Append results to existing file
./cache_sim trace.txt --l1-size 16 >> comparison_results.txt
```

### Filter Output
```bash
# Show only hit rates and AMAT (Linux/Mac)
./cache_sim trace.txt | grep -E "Hit Rate|AMAT"

# Show only hit rates and AMAT (Windows PowerShell)
./cache_sim trace.txt | Select-String "Hit Rate|AMAT"

# Show only prefetcher stats
./cache_sim trace.txt | Select-String "Prefetch"
```

## 🧪 **10. Testing and Validation**

### Test Different Workloads
```bash
# Test with different trace files
./cache_sim trace1.txt --benchmark
./cache_sim trace2.txt --benchmark
./cache_sim trace3.txt --benchmark
```

### Configuration Sensitivity Analysis
```bash
# Test cache size sensitivity
for size in 4 8 16 32 64 128; do
    echo "L1 Size: ${size}KB"
    ./cache_sim trace.txt --l1-size $size | grep "Hit Rate"
done

# Test associativity sensitivity
for assoc in 1 2 4 8; do
    echo "Associativity: ${assoc}-way"
    ./cache_sim trace.txt --l1-assoc $assoc | grep "Hit Rate"
done
```

### Performance Comparison
```bash
# Compare with and without victim cache
echo "Without Victim Cache:"
./cache_sim trace.txt --victim-size 0 | grep "AMAT"

echo "With Victim Cache:"
./cache_sim trace.txt --victim-size 8 | grep "AMAT"

# Compare prefetch degrees
for degree in 0 1 2 4; do
    echo "Prefetch Degree: $degree"
    ./cache_sim trace.txt --prefetch-degree $degree | grep "AMAT"
done
```

## 🎨 **11. Visualization Workflow**

### Complete Visualization Pipeline
```bash
# 1. Generate data and script
./cache_sim trace.txt --visualize

# 2. Check generated files
ls -la cache_stats.csv visualize_cache.py

# 3. Install Python dependencies (if needed)
pip install matplotlib pandas numpy

# 4. Generate plots
python visualize_cache.py

# 5. View generated plots
# cache_performance.png and cache_performance.pdf will be created
```

### Custom Visualization Data
```bash
# Generate data for different configurations
./cache_sim trace.txt --l1-size 8 --visualize
mv cache_stats.csv cache_stats_8kb.csv

./cache_sim trace.txt --l1-size 32 --visualize
mv cache_stats.csv cache_stats_32kb.csv

./cache_sim trace.txt --l1-size 64 --visualize
mv cache_stats.csv cache_stats_64kb.csv
```

## 🏃‍♂️ **12. Quick Commands for Common Tasks**

### Performance Analysis
```bash
./cache_sim trace.txt --benchmark                    # Full benchmark
./cache_sim trace.txt --visualize                    # Generate plots
./cache_sim trace.txt --trace | head -20             # First 20 accesses
```

### Configuration Testing
```bash
./cache_sim trace.txt --l1-size 16 --replacement NRU # Custom config
./cache_sim trace.txt --victim-size 0                # No victim cache
./cache_sim trace.txt --prefetch-degree 4            # Aggressive prefetch
```

### Research and Development
```bash
./cache_sim trace.txt --benchmark --visualize        # Complete analysis
./cache_sim trace.txt --debug --trace                # Debug with trace
./cache_sim trace.txt --replacement LRU --benchmark  # Policy analysis
```

## 📚 **13. Help and Documentation**

### Get Help
```bash
./cache_sim --help                    # Show all options
./cache_sim                          # Show usage message
```

### Example Configurations
```bash
# Educational example (small cache)
./cache_sim trace.txt --l1-size 4 --l1-assoc 2 --trace

# Research example (comprehensive analysis)
./cache_sim trace.txt --l1-size 32 --l2-size 256 --victim-size 8 --benchmark --visualize

# Performance tuning example
./cache_sim trace.txt --replacement NRU --prefetch-degree 2 --victim-size 16
```

This reference covers all available commands and usage patterns for the enhanced cache simulator. Use these commands to perform comprehensive cache analysis, research, and performance optimization.