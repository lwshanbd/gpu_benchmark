#ifndef COMMON_H
#define COMMON_H

#include <hip/hip_runtime.h>
#include <vector>
#include <string>
#include <chrono>
#include <memory>

const int NUM_GPUS = 8;
const int STREAMS_PER_GPU = 8;  // Multiple streams per GPU for true parallelism
const std::vector<size_t> TEST_SIZES = {128 * 1024, 512 * 1024, 2 * 1024 * 1024, 
                                       8 * 1024 * 1024, 32 * 1024 * 1024, 
                                       128 * 1024 * 1024, 256 * 1024 * 1024};  // 128KB to 256MB, progressive *4
const std::vector<int> PARALLEL_LEVELS = {8, 16};  // Reduced from {8, 10, 16, 32}

enum class CommunicationPattern {
    LINEAR_CHAIN,
    HALO_2X4,
    HALO_4X2,
    HALO_2X2X2
};

enum class MappingType {
    DEFAULT,
    OPTIMAL_HORIZONTAL,
    OPTIMAL_VERTICAL,
    OPTIMAL_HORIZONTAL_VERTICAL  // Only for 2x2x2
};

struct GPUMapping {
    std::vector<int> mapping;
    MappingType type;
    std::string name;
    
    GPUMapping(const std::vector<int>& m, MappingType t, const std::string& n) 
        : mapping(m), type(t), name(n) {}
};

struct CommunicationLink {
    int src_gpu;
    int dst_gpu;
    size_t data_size;
    
    CommunicationLink(int s, int d, size_t size) 
        : src_gpu(s), dst_gpu(d), data_size(size) {}
};

struct BenchmarkResult {
    CommunicationPattern pattern;
    MappingType mapping_type;
    std::string test_name;
    size_t data_size;
    int parallel_level;
    double latency_ms;
    double bandwidth_gbps;
    bool success;
    
    BenchmarkResult() : success(false) {}
};

inline std::string patternToString(CommunicationPattern pattern) {
    switch (pattern) {
        case CommunicationPattern::LINEAR_CHAIN: return "LINEAR_CHAIN";
        case CommunicationPattern::HALO_2X4: return "HALO_2X4";
        case CommunicationPattern::HALO_4X2: return "HALO_4X2";
        case CommunicationPattern::HALO_2X2X2: return "HALO_2X2X2";
        default: return "UNKNOWN";
    }
}

inline std::string mappingTypeToString(MappingType type) {
    switch (type) {
        case MappingType::DEFAULT: return "DEFAULT";
        case MappingType::OPTIMAL_HORIZONTAL: return "OPTIMAL_HORIZONTAL";
        case MappingType::OPTIMAL_VERTICAL: return "OPTIMAL_VERTICAL";
        case MappingType::OPTIMAL_HORIZONTAL_VERTICAL: return "OPTIMAL_HORIZONTAL_VERTICAL";
        default: return "UNKNOWN";
    }
}

#define HIP_CHECK(call) \
    do { \
        hipError_t err = call; \
        if (err != hipSuccess) { \
            fprintf(stderr, "HIP error at %s:%d: %s\n", __FILE__, __LINE__, hipGetErrorString(err)); \
            exit(EXIT_FAILURE); \
        } \
    } while (0)

class Timer {
private:
    std::chrono::high_resolution_clock::time_point start_time;
    
public:
    void start() {
        start_time = std::chrono::high_resolution_clock::now();
    }
    
    double elapsed_ms() {
        auto end_time = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
        return duration.count() / 1000.0;
    }
};

#endif // COMMON_H
