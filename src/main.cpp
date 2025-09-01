#include "common.h"
#include "gpu_manager.h"
#include "mapping_strategies.h"
#include "communication_patterns.h"
#include "benchmark_tests.h"
#include "results_analyzer.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <cstring>
#include <chrono>

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]\n"
              << "Options:\n"
              << "  -h, --help           Show this help message\n"
              << "  -t, --test TYPE      Run specific test type (basic, variation, parallel, all)\n"
              << "                       Default: all\n"
              << "  -o, --output FILE    Save results to CSV file\n"
              << "  -v, --verbose        Verbose output\n"
              << "  --topology           Show GPU topology information\n"
              << "  --patterns           Show available communication patterns\n"
              << "  --mappings PATTERN   Show mappings for specific pattern\n"
              << "\nTest Types:\n"
              << "  basic      - Basic tests with uniform data sizes\n"
              << "  variation  - Size variation tests (2D/3D patterns only)\n"
              << "  parallel   - Parallel stress tests\n"
              << "  all        - Run all test types\n"
              << "\nPatterns:\n"
              << "  linear     - Linear chain communication\n"
              << "  2x4        - 2x4 halo exchange\n"
              << "  4x2        - 4x2 halo exchange\n"
              << "  2x2x2      - 2x2x2 cube halo exchange\n";
}

void showTopology(GPUManager& gpu_manager) {
    std::cout << "\n=== GPU Topology Information ===" << std::endl;
    gpu_manager.printTopology();
}

void showPatterns() {
    std::cout << "\n=== Available Communication Patterns ===" << std::endl;
    
    std::vector<CommunicationPattern> patterns = {
        CommunicationPattern::LINEAR_CHAIN,
        CommunicationPattern::HALO_2X4,
        CommunicationPattern::HALO_4X2,
        CommunicationPattern::HALO_2X2X2
    };
    
    for (auto pattern : patterns) {
        std::cout << "\nPattern: " << patternToString(pattern) << std::endl;
        
        switch (pattern) {
            case CommunicationPattern::LINEAR_CHAIN:
                std::cout << "  Description: Linear chain 0->1->2->...->7 (no wrap-around)\n";
                std::cout << "  Dimensionality: 1D\n";
                break;
            case CommunicationPattern::HALO_2X4:
                std::cout << "  Description: 2x4 grid halo exchange\n";
                std::cout << "  Layout: 2 rows, 4 columns\n";
                std::cout << "  Dimensionality: 2D\n";
                break;
            case CommunicationPattern::HALO_4X2:
                std::cout << "  Description: 4x2 grid halo exchange\n";
                std::cout << "  Layout: 4 rows, 2 columns\n";
                std::cout << "  Dimensionality: 2D\n";
                break;
            case CommunicationPattern::HALO_2X2X2:
                std::cout << "  Description: 2x2x2 cube halo exchange\n";
                std::cout << "  Layout: 2x2x2 cube\n";
                std::cout << "  Dimensionality: 3D\n";
                break;
        }
    }
}

void showMappings(const std::string& pattern_str) {
    CommunicationPattern pattern;
    
    if (pattern_str == "linear") {
        pattern = CommunicationPattern::LINEAR_CHAIN;
    } else if (pattern_str == "2x4") {
        pattern = CommunicationPattern::HALO_2X4;
    } else if (pattern_str == "4x2") {
        pattern = CommunicationPattern::HALO_4X2;
    } else if (pattern_str == "2x2x2") {
        pattern = CommunicationPattern::HALO_2X2X2;
    } else {
        std::cerr << "Unknown pattern: " << pattern_str << std::endl;
        return;
    }
    
    std::cout << "\n=== Mappings for " << patternToString(pattern) << " ===" << std::endl;
    
    auto mappings = MappingStrategies::getAllMappingsForPattern(pattern);
    for (const auto& mapping : mappings) {
        MappingStrategies::printMapping(mapping, pattern);
    }
}

int main(int argc, char* argv[]) {
    std::string test_type = "all";
    std::string output_file;
    bool verbose = false;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printUsage(argv[0]);
            return 0;
        } else if (strcmp(argv[i], "-t") == 0 || strcmp(argv[i], "--test") == 0) {
            if (i + 1 < argc) {
                test_type = argv[++i];
            } else {
                std::cerr << "Error: --test requires an argument" << std::endl;
                return 1;
            }
        } else if (strcmp(argv[i], "-o") == 0 || strcmp(argv[i], "--output") == 0) {
            if (i + 1 < argc) {
                output_file = argv[++i];
            } else {
                std::cerr << "Error: --output requires an argument" << std::endl;
                return 1;
            }
        } else if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose = true;
        } else if (strcmp(argv[i], "--topology") == 0) {
            GPUManager gpu_manager;
            if (gpu_manager.initialize()) {
                showTopology(gpu_manager);
            }
            return 0;
        } else if (strcmp(argv[i], "--patterns") == 0) {
            showPatterns();
            return 0;
        } else if (strcmp(argv[i], "--mappings") == 0) {
            if (i + 1 < argc) {
                showMappings(argv[++i]);
            } else {
                std::cerr << "Error: --mappings requires a pattern argument" << std::endl;
                return 1;
            }
            return 0;
        } else {
            std::cerr << "Unknown option: " << argv[i] << std::endl;
            printUsage(argv[0]);
            return 1;
        }
    }
    
    std::cout << "GPU Communication Benchmark Tool" << std::endl;
    std::cout << "=================================" << std::endl;
    
    // Initialize GPU manager
    GPUManager gpu_manager;
    if (!gpu_manager.initialize()) {
        std::cerr << "Failed to initialize GPU manager" << std::endl;
        return 1;
    }
    
    if (verbose) {
        showTopology(gpu_manager);
    }
    
    // Initialize benchmark tests
    BenchmarkTests benchmark(&gpu_manager);
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Run tests based on type
    if (test_type == "basic") {
        benchmark.runBasicTests();
    } else if (test_type == "variation") {
        benchmark.runSizeVariationTests();
    } else if (test_type == "parallel") {
        benchmark.runParallelStressTests();
    } else if (test_type == "all") {
        benchmark.runAllTests();
    } else {
        std::cerr << "Unknown test type: " << test_type << std::endl;
        std::cerr << "Valid types: basic, variation, parallel, all" << std::endl;
        return 1;
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(end_time - start_time);
    
    // Get results
    const auto& results = benchmark.getResults();
    
    std::cout << "\n\nBenchmark completed in " << duration.count() << " seconds." << std::endl;
    
    // Display results
    if (verbose) {
        ResultsAnalyzer::printResults(results);
    }
    
    // Generate summary report
    ResultsAnalyzer::generateSummaryReport(results);
    
    // Save to CSV if requested
    if (!output_file.empty()) {
        ResultsAnalyzer::saveResultsToCSV(results, output_file);
    }
    
    return 0;
}
