# GPU Communication Benchmark

A communication performance testing tool designed specifically for AMD GPUs, using HIP for GPU-to-GPU P2P asynchronous communication testing.

## Features

- **Multiple Communication Patterns**: Supports 4 communication patterns including linear chain, 2x4 halo, 4x2 halo, and 2x2x2 cubic halo
- **Multiple GPU Mapping Strategies**: Each communication pattern has mapping strategies optimized for GPU hardware topology
- **Comprehensive Test Coverage**: Includes basic tests, size variation tests, and parallel stress tests
- **Asynchronous P2P Communication**: Uses only HIP peer-to-peer asynchronous communication, avoiding NCCL/RCCL/MPI
- **Detailed Performance Analysis**: Provides performance metrics like latency, bandwidth, and comprehensive analysis reports

## Hardware Requirements

- 8 AMD GPUs
- GPUs supporting HIP P2P access
- ROCm/HIP runtime environment

## Build and Installation

### Prerequisites

Ensure ROCm/HIP development environment is installed:

```bash
# Check if HIP is available
hipcc --version
```

### Building

```bash
# Use the provided build script
./build.sh
```

Or build manually:

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=hipcc
make -j$(nproc)
```

## Usage

### Basic Usage

```bash
cd build

# Show help information
./gpu_benchmark --help

# View GPU topology
./gpu_benchmark --topology

# View available communication patterns
./gpu_benchmark --patterns

# View mapping strategies for a specific pattern
./gpu_benchmark --mappings 2x4
```

### Running Tests

```bash
# Run all tests
./gpu_benchmark -t all

# Run only basic tests
./gpu_benchmark -t basic

# Run size variation tests
./gpu_benchmark -t variation

# Run parallel stress tests
./gpu_benchmark -t parallel

# Detailed output and save results to CSV
./gpu_benchmark -t all -v -o results.csv
```

## Test Types Description

### Basic Tests
- Tests all communication patterns and mapping strategies
- Uses fixed data sizes: 16KB, 128KB, 4MB, 16MB, 128MB
- Only one transfer per link

### Size Variation Tests
- Only applicable to 2D and 3D communication patterns
- Uses different data transfer volumes in different directions
- Ratio settings: 2:1 (2D mode), 2:1:1 (3D mode)

### Parallel Stress Tests
- Multiple simultaneous transfers on each communication link
- Parallel levels: 8, 10, 16, 32 concurrent transfers
- Tests P2P link saturation performance

## Communication Patterns in Detail

### 1. Linear Chain
```
0 -> 1 -> 2 -> 3 -> 4 -> 5 -> 6 -> 7
```
- **Default Mapping**: 0,1,2,3,4,5,6,7
- **Optimized Mapping**: 1,0,6,7,5,4,2,3 (utilizing high-bandwidth connections)

### 2. 2x4 Halo Exchange
```
[0] [1] [2] [3]
[4] [5] [6] [7]
```
- **Default Mapping**: 0,1,2,3,4,5,6,7
- **Vertical Optimization**: 0,6,2,4,1,7,3,5
- **Horizontal Optimization**: 0,1,2,3,6,7,4,5

### 3. 4x2 Halo Exchange
```
[0] [1]
[2] [3]
[4] [5]
[6] [7]
```
- **Default Mapping**: 0,1,2,3,4,5,6,7
- **Vertical Optimization**: 0,6,1,7,2,4,3,5
- **Horizontal Optimization**: 0,1,6,7,2,3,4,5

### 4. 2x2x2 Cubic Halo Exchange
```
Top plane:        Bottom plane:
[0] [1]          [4] [5]
[2] [3]          [6] [7]
```
- **Default Mapping**: 0,1,2,3,4,5,6,7
- **Vertical Optimization**: 0,6,2,4,1,7,3,5
- **Horizontal Optimization**: 0,1,6,7,2,3,4,5
- **Horizontal-Vertical Optimization**: 0,6,1,7,2,4,3,5

## Hardware Topology Assumptions

Based on your GPU configuration, the benchmark assumes the following hardware connections:

- **High Bandwidth Pairs**: GPU 0-1, 2-3, 4-5, 6-7 (same physical card)
- **Medium Bandwidth Connections**: GPU 0-6, 2-4 (via Infinity Fabric)
- **Bandwidth Clusters**: Two clusters {0,1,6,7} and {2,3,4,5}

Optimized mapping strategies are designed based on this hardware topology.

## Output Interpretation

After test completion, you will see:

1. **Detailed Results Table** (with `-v` parameter)
2. **Comprehensive Analysis Report**: Including success rate, average performance, etc.
3. **Pattern Comparison**: Performance comparison of different communication patterns
4. **Mapping Comparison**: Performance comparison of different mapping strategies for each pattern
5. **CSV File** (if `-o` parameter is specified)

## Performance Metrics

- **Latency**: Total time to complete all communications (milliseconds)
- **Bandwidth**: Total data volume / total time (GB/s)
- **Success Rate**: Proportion of successfully completed tests

## Troubleshooting

### Common Issues

1. **"Need 8 GPUs, but only X available"**
   - Ensure 8 GPUs are available in the system

2. **P2P access failed**
   - Check if GPUs support P2P access
   - Verify GPU hardware and driver support

3. **Compilation errors**
   - Ensure complete ROCm/HIP development environment is installed
   - Check CMake version (requires 3.16+)

### Debug Options

```bash
# Only view topology information, no tests
./gpu_benchmark --topology

# Check if mapping is correct for a specific pattern
./gpu_benchmark --mappings linear
```

## Customization and Extension

Code structure is clear and easy to extend:

- `src/mapping_strategies.cpp`: Add new mapping strategies
- `src/communication_patterns.cpp`: Add new communication patterns
- `src/benchmark_tests.cpp`: Modify test logic
- `include/common.h`: Adjust test parameters

## License

This tool is specially developed for your needs in GPU communication performance testing and analysis.