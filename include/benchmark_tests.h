#ifndef BENCHMARK_TESTS_H
#define BENCHMARK_TESTS_H

#include "common.h"
#include "gpu_manager.h"
#include "communication_patterns.h"
#include <future>

struct MemoryBuffer {
    void* ptr;
    size_t size;
    int gpu_id;
    
    MemoryBuffer(void* p, size_t s, int g) : ptr(p), size(s), gpu_id(g) {}
};

class BenchmarkTests {
private:
    GPUManager* gpu_manager;
    std::vector<BenchmarkResult> results;
    
public:
    BenchmarkTests(GPUManager* manager);
    ~BenchmarkTests();
    
    void runBasicTests();
    void runSizeVariationTests();
    void runParallelStressTests();
    
    void runAllTests();
    
    const std::vector<BenchmarkResult>& getResults() const { return results; }
    void clearResults() { results.clear(); }
    
private:
    BenchmarkResult runSingleTest(
        CommunicationPattern pattern,
        const GPUMapping& mapping,
        const std::vector<CommunicationLink>& links,
        int parallel_level = 1,
        const std::string& test_name = "basic"
    );
    
    std::vector<MemoryBuffer> allocateBuffers(
        const std::vector<CommunicationLink>& links,
        int parallel_level
    );
    
    void freeBuffers(const std::vector<MemoryBuffer>& buffers);
    
    void initializeBuffers(const std::vector<MemoryBuffer>& buffers);
    
    bool executeAsyncTransfers(
        const std::vector<CommunicationLink>& links,
        const std::vector<MemoryBuffer>& src_buffers,
        const std::vector<MemoryBuffer>& dst_buffers,
        int parallel_level,
        Timer& timer
    );
    
    double calculateBandwidth(size_t total_bytes, double time_ms);
    
    std::vector<std::future<bool>> createParallelTransfers(
        const CommunicationLink& link,
        const std::vector<MemoryBuffer>& src_buffers,
        const std::vector<MemoryBuffer>& dst_buffers,
        int parallel_level,
        int link_index
    );
};

#endif // BENCHMARK_TESTS_H
