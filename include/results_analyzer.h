#ifndef RESULTS_ANALYZER_H
#define RESULTS_ANALYZER_H

#include "common.h"
#include <fstream>

class ResultsAnalyzer {
public:
    static void printResults(const std::vector<BenchmarkResult>& results);
    static void saveResultsToCSV(const std::vector<BenchmarkResult>& results, const std::string& filename);
    static void generateSummaryReport(const std::vector<BenchmarkResult>& results);
    
    static void compareMapping(const std::vector<BenchmarkResult>& results, CommunicationPattern pattern);
    static void comparePatterns(const std::vector<BenchmarkResult>& results);
    
private:
    static void printResultHeader();
    static void printResultRow(const BenchmarkResult& result);
    
    static double getAverageBandwidth(
        const std::vector<BenchmarkResult>& results,
        CommunicationPattern pattern,
        MappingType mapping,
        const std::string& test_type = ""
    );
    
    static double getAverageLatency(
        const std::vector<BenchmarkResult>& results,
        CommunicationPattern pattern,
        MappingType mapping,
        const std::string& test_type = ""
    );
    
    static std::vector<BenchmarkResult> filterResults(
        const std::vector<BenchmarkResult>& results,
        CommunicationPattern pattern,
        MappingType mapping = MappingType::DEFAULT,
        const std::string& test_type = ""
    );
};

#endif // RESULTS_ANALYZER_H
