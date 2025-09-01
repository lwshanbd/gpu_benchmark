#include "benchmark_tests.h"
#include "mapping_strategies.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <random>
#include <thread>
#include <vector>

BenchmarkTests::BenchmarkTests(GPUManager* manager) : gpu_manager(manager) {
    if (!gpu_manager) {
        throw std::runtime_error("GPU Manager is null");
    }
}

BenchmarkTests::~BenchmarkTests() {
}

void BenchmarkTests::runBasicTests() {
    std::cout << "\n=== Running Basic Tests ===" << std::endl;
    
    std::vector<CommunicationPattern> patterns = {
        CommunicationPattern::LINEAR_CHAIN,
        CommunicationPattern::HALO_2X4,
        CommunicationPattern::HALO_4X2,
        CommunicationPattern::HALO_2X2X2
    };
    
    for (auto pattern : patterns) {
        std::cout << "\nTesting pattern: " << patternToString(pattern) << std::endl;
        
        auto mappings = MappingStrategies::getAllMappingsForPattern(pattern);
        
        for (const auto& mapping : mappings) {
            std::cout << "  Testing mapping: " << mapping.name << std::endl;
            
            for (size_t test_size : TEST_SIZES) {
                auto links = CommunicationPatterns::generatePatternLinks(
                    pattern, mapping, test_size);
                
                auto result = runSingleTest(pattern, mapping, links, 1, "basic");
                result.data_size = test_size;
                results.push_back(result);
                
                if (result.success) {
                    std::cout << "    Size " << test_size / 1024 << "KB: " 
                              << std::fixed << std::setprecision(2) 
                              << result.latency_ms << "ms, " 
                              << result.bandwidth_gbps << "GB/s" << std::endl;
                } else {
                    std::cout << "    Size " << test_size / 1024 << "KB: FAILED" << std::endl;
                }
            }
        }
    }
}

void BenchmarkTests::runSizeVariationTests() {
    std::cout << "\n=== Running Size Variation Tests ===" << std::endl;
    
    std::vector<CommunicationPattern> patterns = {
        CommunicationPattern::HALO_2X4,
        CommunicationPattern::HALO_4X2,
        CommunicationPattern::HALO_2X2X2
    };
    
    for (auto pattern : patterns) {
        if (pattern == CommunicationPattern::LINEAR_CHAIN) continue;
        
        std::cout << "\nTesting size variations for: " << patternToString(pattern) << std::endl;
        
        auto mappings = MappingStrategies::getAllMappingsForPattern(pattern);
        auto size_ratios = CommunicationPatterns::getTestSizeRatios(pattern);
        
        for (const auto& mapping : mappings) {
            std::cout << "  Testing mapping: " << mapping.name << std::endl;
            
            for (size_t base_size : {4 * 1024 * 1024, 16 * 1024 * 1024}) {
                for (const auto& ratios : size_ratios) {
                    auto links = CommunicationPatterns::generatePatternLinks(
                        pattern, mapping, base_size, ratios);
                    
                    std::string test_name = "size_variation";
                    for (size_t i = 0; i < ratios.size(); i++) {
                        test_name += "_" + std::to_string(static_cast<int>(ratios[i]));
                    }
                    
                    auto result = runSingleTest(pattern, mapping, links, 1, test_name);
                    result.data_size = base_size;
                    results.push_back(result);
                    
                    if (result.success) {
                        std::cout << "    Base " << base_size / (1024*1024) << "MB, ratios [";
                        for (size_t i = 0; i < ratios.size(); i++) {
                            if (i > 0) std::cout << ",";
                            std::cout << ratios[i];
                        }
                        std::cout << "]: " << std::fixed << std::setprecision(2) 
                                  << result.latency_ms << "ms, " 
                                  << result.bandwidth_gbps << "GB/s" << std::endl;
                    }
                }
            }
        }
    }
}

void BenchmarkTests::runParallelStressTests() {
    std::cout << "\n=== Running Parallel Stress Tests ===" << std::endl;
    
    std::vector<CommunicationPattern> patterns = {
        CommunicationPattern::LINEAR_CHAIN,
        CommunicationPattern::HALO_2X4,
        CommunicationPattern::HALO_4X2,
        CommunicationPattern::HALO_2X2X2
    };
    
    for (auto pattern : patterns) {
        std::cout << "\nTesting parallel stress for: " << patternToString(pattern) << std::endl;
        
        auto mappings = MappingStrategies::getAllMappingsForPattern(pattern);
        
        for (const auto& mapping : mappings) {
            std::cout << "  Testing mapping: " << mapping.name << std::endl;
            
            for (size_t test_size : {4 * 1024 * 1024, 16 * 1024 * 1024}) {
                auto links = CommunicationPatterns::generatePatternLinks(
                    pattern, mapping, test_size);
                
                for (int parallel_level : PARALLEL_LEVELS) {
                    auto result = runSingleTest(pattern, mapping, links, 
                                               parallel_level, "parallel_stress");
                    result.data_size = test_size;
                    result.parallel_level = parallel_level;
                    results.push_back(result);
                    
                    if (result.success) {
                        std::cout << "    Size " << test_size / (1024*1024) << "MB, "
                                  << "Parallel " << parallel_level << ": "
                                  << std::fixed << std::setprecision(2) 
                                  << result.latency_ms << "ms, " 
                                  << result.bandwidth_gbps << "GB/s" << std::endl;
                    }
                }
            }
        }
    }
}

void BenchmarkTests::runAllTests() {
    std::cout << "Starting comprehensive GPU communication benchmark..." << std::endl;
    
    runBasicTests();
    runSizeVariationTests();
    runParallelStressTests();
    
    std::cout << "\nAll tests completed. Total results: " << results.size() << std::endl;
}

BenchmarkResult BenchmarkTests::runSingleTest(
    CommunicationPattern pattern,
    const GPUMapping& mapping,
    const std::vector<CommunicationLink>& links,
    int parallel_level,
    const std::string& test_name) {
    
    BenchmarkResult result;
    result.pattern = pattern;
    result.mapping_type = mapping.type;
    result.test_name = test_name;
    result.parallel_level = parallel_level;
    result.success = false;
    
    if (links.empty()) {
        return result;
    }
    
    const int NUM_WARMUP_RUNS = 10;
    const int NUM_MEASUREMENT_RUNS = 20;
    
    try {
        // Allocate buffers for all transfers
        auto src_buffers = allocateBuffers(links, parallel_level);
        auto dst_buffers = allocateBuffers(links, parallel_level);
        
        // Initialize source buffers with test data
        initializeBuffers(src_buffers);
        
        // Warmup runs to establish P2P connections and eliminate first-run overhead
        for (int w = 0; w < NUM_WARMUP_RUNS; w++) {
            Timer warmup_timer;
            executeAsyncTransfers(links, src_buffers, dst_buffers, parallel_level, warmup_timer);
        }
        
        // Measurement runs
        std::vector<double> latencies;
        for (int m = 0; m < NUM_MEASUREMENT_RUNS; m++) {
            Timer timer;
            bool transfer_success = executeAsyncTransfers(links, src_buffers, dst_buffers, 
                                                         parallel_level, timer);
            
            if (transfer_success) {
                latencies.push_back(timer.elapsed_ms());
            }
        }
        
        if (!latencies.empty()) {
            // Use the average of middle values to avoid outliers
            std::sort(latencies.begin(), latencies.end());
            
            // Take average of middle 40% of results (remove top 30% and bottom 30%)
            size_t total_count = latencies.size();
            size_t remove_count = total_count * 30 / 100;  // Remove 30% from each end
            size_t start_idx = remove_count;
            size_t end_idx = total_count - remove_count;
            
            // Ensure we have at least 1 sample
            if (start_idx >= end_idx) {
                start_idx = 0;
                end_idx = total_count;
            }
            
            double sum = 0.0;
            for (size_t i = start_idx; i < end_idx; i++) {
                sum += latencies[i];
            }
            result.latency_ms = sum / (end_idx - start_idx);
            
            // Calculate total bytes transferred
            size_t total_bytes = 0;
            for (const auto& link : links) {
                total_bytes += link.data_size * parallel_level;
            }
            
            result.bandwidth_gbps = calculateBandwidth(total_bytes, result.latency_ms);
            result.success = true;
        }
        
        // Clean up
        freeBuffers(src_buffers);
        freeBuffers(dst_buffers);
        
    } catch (const std::exception& e) {
        std::cerr << "Error in test execution: " << e.what() << std::endl;
    }
    
    return result;
}

std::vector<MemoryBuffer> BenchmarkTests::allocateBuffers(
    const std::vector<CommunicationLink>& links,
    int parallel_level) {
    
    std::vector<MemoryBuffer> buffers;
    
    for (size_t i = 0; i < links.size(); i++) {
        for (int p = 0; p < parallel_level; p++) {
            const auto& link = links[i];
            
            // Allocate source buffer on source GPU
            void* src_ptr = gpu_manager->allocateMemory(link.src_gpu, link.data_size);
            buffers.emplace_back(src_ptr, link.data_size, link.src_gpu);
            
            // Allocate destination buffer on destination GPU
            void* dst_ptr = gpu_manager->allocateMemory(link.dst_gpu, link.data_size);
            buffers.emplace_back(dst_ptr, link.data_size, link.dst_gpu);
        }
    }
    
    return buffers;
}

void BenchmarkTests::freeBuffers(const std::vector<MemoryBuffer>& buffers) {
    for (const auto& buffer : buffers) {
        gpu_manager->freeMemory(buffer.ptr);
    }
}

void BenchmarkTests::initializeBuffers(const std::vector<MemoryBuffer>& buffers) {
    static const size_t PATTERN_SIZE = 4096;  // 4KB pattern
    
    for (size_t buffer_idx = 0; buffer_idx < buffers.size(); buffer_idx++) {
        const auto& buffer = buffers[buffer_idx];
        HIP_CHECK(hipSetDevice(buffer.gpu_id));
        
        // Generate unique pattern for each buffer using buffer index, GPU ID and ptr address
        std::vector<uint8_t> unique_pattern(PATTERN_SIZE);
        uint32_t buffer_seed = static_cast<uint32_t>(
            (buffer_idx << 16) | 
            (buffer.gpu_id << 8) | 
            (reinterpret_cast<uintptr_t>(buffer.ptr) & 0xFF)
        );
        
        // Create unique pattern with buffer-specific seed
        for (size_t i = 0; i < PATTERN_SIZE; i++) {
            // Use buffer seed and position to create unique pattern
            unique_pattern[i] = static_cast<uint8_t>(
                (buffer_seed + i) ^ 
                ((buffer_seed >> 8) + (i >> 4)) ^ 
                (buffer_idx & 0xFF)
            );
        }
        
        // Fill buffer with unique pattern
        size_t remaining = buffer.size;
        size_t offset = 0;
        
        while (remaining > 0) {
            size_t copy_size = std::min(remaining, PATTERN_SIZE);
            HIP_CHECK(hipMemcpy(
                static_cast<uint8_t*>(buffer.ptr) + offset,
                unique_pattern.data(),
                copy_size,
                hipMemcpyHostToDevice
            ));
            offset += copy_size;
            remaining -= copy_size;
        }
    }
}

bool BenchmarkTests::executeAsyncTransfers(
    const std::vector<CommunicationLink>& links,
    const std::vector<MemoryBuffer>& src_buffers,
    const std::vector<MemoryBuffer>& dst_buffers,
    int parallel_level,
    Timer& timer) {
    
    std::vector<std::future<bool>> futures;
    
    // Launch all transfers asynchronously (don't include launch overhead in timing)
    for (size_t i = 0; i < links.size(); i++) {
        auto link_futures = createParallelTransfers(links[i], src_buffers, dst_buffers, 
                                                   parallel_level, i);
        // Move futures since std::future is not copyable
        for (auto& future : link_futures) {
            futures.push_back(std::move(future));
        }
    }
    
    // Start timing after all transfers are launched
    timer.start();
    
    // Wait for all transfers to complete
    bool all_success = true;
    for (auto& future : futures) {
        if (!future.get()) {
            all_success = false;
        }
    }
    
    // Synchronize all streams to ensure all GPU work is complete
    if (!gpu_manager->synchronizeAllStreams()) {
        all_success = false;
    }
    
    return all_success;
}

double BenchmarkTests::calculateBandwidth(size_t total_bytes, double time_ms) {
    if (time_ms <= 0) return 0.0;
    
    // Convert to GB/s (1 GB = 1e9 bytes)
    double bandwidth_bps = total_bytes / (time_ms / 1000.0);
    return bandwidth_bps / 1e9;
}

std::vector<std::future<bool>> BenchmarkTests::createParallelTransfers(
    const CommunicationLink& link,
    const std::vector<MemoryBuffer>& src_buffers,
    const std::vector<MemoryBuffer>& dst_buffers,
    int parallel_level,
    int link_index) {
    
    std::vector<std::future<bool>> futures;
    
    for (int p = 0; p < parallel_level; p++) {
        int buffer_index = link_index * parallel_level * 2 + p * 2;
        
        if (buffer_index + 1 < src_buffers.size() && buffer_index + 1 < dst_buffers.size()) {
            const auto& src_buf = src_buffers[buffer_index];
            const auto& dst_buf = dst_buffers[buffer_index + 1];
            
            // Use different streams for each parallel transfer to ensure true parallelism
            int stream_id = p % STREAMS_PER_GPU;
            hipStream_t stream = gpu_manager->getStream(link.src_gpu, stream_id);
            
            auto future = std::async(std::launch::async, [=]() -> bool {
                return gpu_manager->asyncMemcpy(dst_buf.ptr, src_buf.ptr, link.data_size,
                                               link.dst_gpu, link.src_gpu, stream);
            });
            
            futures.push_back(std::move(future));
        }
    }
    
    return futures;
}
