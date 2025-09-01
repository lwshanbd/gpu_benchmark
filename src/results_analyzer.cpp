#include "results_analyzer.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <numeric>
#include <map>
#include <fstream>

void ResultsAnalyzer::printResults(const std::vector<BenchmarkResult>& results) {
    if (results.empty()) {
        std::cout << "No results to display." << std::endl;
        return;
    }
    
    printResultHeader();
    
    for (const auto& result : results) {
        printResultRow(result);
    }
}

void ResultsAnalyzer::saveResultsToCSV(const std::vector<BenchmarkResult>& results, const std::string& filename) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << " for writing." << std::endl;
        return;
    }
    
    // Write header
    file << "Pattern,Mapping,TestName,DataSize(KB),ParallelLevel,Latency(ms),Bandwidth(GB/s),Success\n";
    
    // Write results
    for (const auto& result : results) {
        file << patternToString(result.pattern) << ","
             << mappingTypeToString(result.mapping_type) << ","
             << result.test_name << ","
             << result.data_size / 1024 << ","
             << result.parallel_level << ","
             << std::fixed << std::setprecision(3) << result.latency_ms << ","
             << std::fixed << std::setprecision(3) << result.bandwidth_gbps << ","
             << (result.success ? "SUCCESS" : "FAILED") << "\n";
    }
    
    file.close();
    std::cout << "Results saved to: " << filename << std::endl;
}

void ResultsAnalyzer::generateSummaryReport(const std::vector<BenchmarkResult>& results) {
    if (results.empty()) {
        std::cout << "No results to analyze." << std::endl;
        return;
    }
    
    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "                        BENCHMARK SUMMARY REPORT" << std::endl;
    std::cout << std::string(80, '=') << std::endl;
    
    // Overall statistics
    int total_tests = results.size();
    int successful_tests = std::count_if(results.begin(), results.end(), 
                                        [](const BenchmarkResult& r) { return r.success; });
    
    std::cout << "\nOverall Statistics:" << std::endl;
    std::cout << "  Total tests: " << total_tests << std::endl;
    std::cout << "  Successful tests: " << successful_tests << std::endl;
    std::cout << "  Success rate: " << std::fixed << std::setprecision(1) 
              << (100.0 * successful_tests / total_tests) << "%" << std::endl;
    
    // Pattern comparison
    comparePatterns(results);
    
    // Mapping comparison for each pattern
    std::vector<CommunicationPattern> patterns = {
        CommunicationPattern::LINEAR_CHAIN,
        CommunicationPattern::HALO_2X4,
        CommunicationPattern::HALO_4X2,
        CommunicationPattern::HALO_2X2X2
    };
    
    for (auto pattern : patterns) {
        compareMapping(results, pattern);
    }
}

void ResultsAnalyzer::compareMapping(const std::vector<BenchmarkResult>& results, CommunicationPattern pattern) {
    std::cout << "\n" << std::string(60, '-') << std::endl;
    std::cout << "Mapping Comparison for " << patternToString(pattern) << std::endl;
    std::cout << std::string(60, '-') << std::endl;
    
    std::vector<MappingType> mappings = {
        MappingType::DEFAULT,
        MappingType::OPTIMAL_HORIZONTAL,
        MappingType::OPTIMAL_VERTICAL
    };
    
    if (pattern == CommunicationPattern::HALO_2X2X2) {
        mappings.push_back(MappingType::OPTIMAL_HORIZONTAL_VERTICAL);
    }
    
    std::cout << std::setw(25) << "Mapping Type"
              << std::setw(15) << "Avg Latency"
              << std::setw(15) << "Avg Bandwidth"
              << std::setw(10) << "Tests" << std::endl;
    
    for (auto mapping : mappings) {
        auto filtered_results = filterResults(results, pattern, mapping);
        
        if (!filtered_results.empty()) {
            double avg_latency = getAverageLatency(results, pattern, mapping);
            double avg_bandwidth = getAverageBandwidth(results, pattern, mapping);
            
            std::cout << std::setw(25) << mappingTypeToString(mapping)
                      << std::setw(15) << std::fixed << std::setprecision(2) << avg_latency << "ms"
                      << std::setw(15) << std::fixed << std::setprecision(2) << avg_bandwidth << "GB/s"
                      << std::setw(10) << filtered_results.size() << std::endl;
        }
    }
}

void ResultsAnalyzer::comparePatterns(const std::vector<BenchmarkResult>& results) {
    std::cout << "\n" << std::string(60, '-') << std::endl;
    std::cout << "Communication Pattern Comparison" << std::endl;
    std::cout << std::string(60, '-') << std::endl;
    
    std::vector<CommunicationPattern> patterns = {
        CommunicationPattern::LINEAR_CHAIN,
        CommunicationPattern::HALO_2X4,
        CommunicationPattern::HALO_4X2,
        CommunicationPattern::HALO_2X2X2
    };
    
    std::cout << std::setw(20) << "Pattern"
              << std::setw(15) << "Avg Latency"
              << std::setw(15) << "Avg Bandwidth"
              << std::setw(10) << "Tests" << std::endl;
    
    for (auto pattern : patterns) {
        auto filtered_results = filterResults(results, pattern);
        
        if (!filtered_results.empty()) {
            double avg_latency = getAverageLatency(results, pattern, MappingType::DEFAULT);
            double avg_bandwidth = getAverageBandwidth(results, pattern, MappingType::DEFAULT);
            
            std::cout << std::setw(20) << patternToString(pattern)
                      << std::setw(15) << std::fixed << std::setprecision(2) << avg_latency << "ms"
                      << std::setw(15) << std::fixed << std::setprecision(2) << avg_bandwidth << "GB/s"
                      << std::setw(10) << filtered_results.size() << std::endl;
        }
    }
}

void ResultsAnalyzer::printResultHeader() {
    std::cout << "\n" << std::string(120, '-') << std::endl;
    std::cout << std::setw(15) << "Pattern"
              << std::setw(20) << "Mapping"
              << std::setw(15) << "Test Type"
              << std::setw(12) << "Size(KB)"
              << std::setw(10) << "Parallel"
              << std::setw(12) << "Latency(ms)"
              << std::setw(15) << "Bandwidth(GB/s)"
              << std::setw(10) << "Status" << std::endl;
    std::cout << std::string(120, '-') << std::endl;
}

void ResultsAnalyzer::printResultRow(const BenchmarkResult& result) {
    std::cout << std::setw(15) << patternToString(result.pattern)
              << std::setw(20) << mappingTypeToString(result.mapping_type)
              << std::setw(15) << result.test_name
              << std::setw(12) << result.data_size / 1024
              << std::setw(10) << result.parallel_level
              << std::setw(12) << std::fixed << std::setprecision(3) << result.latency_ms
              << std::setw(15) << std::fixed << std::setprecision(3) << result.bandwidth_gbps
              << std::setw(10) << (result.success ? "SUCCESS" : "FAILED") << std::endl;
}

double ResultsAnalyzer::getAverageBandwidth(
    const std::vector<BenchmarkResult>& results,
    CommunicationPattern pattern,
    MappingType mapping,
    const std::string& test_type) {
    
    auto filtered = filterResults(results, pattern, mapping, test_type);
    
    if (filtered.empty()) return 0.0;
    
    double sum = std::accumulate(filtered.begin(), filtered.end(), 0.0,
                                [](double acc, const BenchmarkResult& r) {
                                    return r.success ? acc + r.bandwidth_gbps : acc;
                                });
    
    int count = std::count_if(filtered.begin(), filtered.end(),
                             [](const BenchmarkResult& r) { return r.success; });
    
    return count > 0 ? sum / count : 0.0;
}

double ResultsAnalyzer::getAverageLatency(
    const std::vector<BenchmarkResult>& results,
    CommunicationPattern pattern,
    MappingType mapping,
    const std::string& test_type) {
    
    auto filtered = filterResults(results, pattern, mapping, test_type);
    
    if (filtered.empty()) return 0.0;
    
    double sum = std::accumulate(filtered.begin(), filtered.end(), 0.0,
                                [](double acc, const BenchmarkResult& r) {
                                    return r.success ? acc + r.latency_ms : acc;
                                });
    
    int count = std::count_if(filtered.begin(), filtered.end(),
                             [](const BenchmarkResult& r) { return r.success; });
    
    return count > 0 ? sum / count : 0.0;
}

std::vector<BenchmarkResult> ResultsAnalyzer::filterResults(
    const std::vector<BenchmarkResult>& results,
    CommunicationPattern pattern,
    MappingType mapping,
    const std::string& test_type) {
    
    std::vector<BenchmarkResult> filtered;
    
    std::copy_if(results.begin(), results.end(), std::back_inserter(filtered),
                [pattern, mapping, test_type](const BenchmarkResult& r) {
                    bool pattern_match = (r.pattern == pattern);
                    bool mapping_match = (mapping == MappingType::DEFAULT) || (r.mapping_type == mapping);
                    bool test_type_match = test_type.empty() || (r.test_name.find(test_type) != std::string::npos);
                    
                    return pattern_match && mapping_match && test_type_match;
                });
    
    return filtered;
}
