#ifndef COMMUNICATION_PATTERNS_H
#define COMMUNICATION_PATTERNS_H

#include "common.h"

class CommunicationPatterns {
public:
    static std::vector<CommunicationLink> generateLinearChain(
        const GPUMapping& mapping, 
        size_t base_size, 
        const std::vector<double>& size_ratios = {1.0}
    );
    
    static std::vector<CommunicationLink> generateHalo2x4(
        const GPUMapping& mapping, 
        size_t base_size, 
        const std::vector<double>& size_ratios = {1.0, 1.0}  // horizontal, vertical
    );
    
    static std::vector<CommunicationLink> generateHalo4x2(
        const GPUMapping& mapping, 
        size_t base_size, 
        const std::vector<double>& size_ratios = {1.0, 1.0}  // horizontal, vertical
    );
    
    static std::vector<CommunicationLink> generateHalo2x2x2(
        const GPUMapping& mapping, 
        size_t base_size, 
        const std::vector<double>& size_ratios = {1.0, 1.0, 1.0}  // x, y, z
    );
    
    static std::vector<CommunicationLink> generatePatternLinks(
        CommunicationPattern pattern,
        const GPUMapping& mapping,
        size_t base_size,
        const std::vector<double>& size_ratios = {}
    );
    
    static std::vector<std::vector<double>> getTestSizeRatios(CommunicationPattern pattern);
    
private:
    static void addBidirectionalLink(
        std::vector<CommunicationLink>& links,
        int gpu1, int gpu2, size_t size
    );
};

#endif // COMMUNICATION_PATTERNS_H
