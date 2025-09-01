#include "communication_patterns.h"
#include <iostream>

std::vector<CommunicationLink> CommunicationPatterns::generateLinearChain(
    const GPUMapping& mapping, 
    size_t base_size, 
    const std::vector<double>& size_ratios) {
    
    std::vector<CommunicationLink> links;
    
    // Linear chain: 0->1, 1->2, 2->3, ..., 6->7 (no wrap around)
    for (int i = 0; i < NUM_GPUS - 1; i++) {
        int src_gpu = mapping.mapping[i];
        int dst_gpu = mapping.mapping[i + 1];
        size_t transfer_size = static_cast<size_t>(base_size * size_ratios[0]);
        
        links.emplace_back(src_gpu, dst_gpu, transfer_size);
    }
    
    return links;
}

std::vector<CommunicationLink> CommunicationPatterns::generateHalo2x4(
    const GPUMapping& mapping, 
    size_t base_size, 
    const std::vector<double>& size_ratios) {
    
    std::vector<CommunicationLink> links;
    
    // 2x4 grid halo exchange
    // Grid layout:
    // [0] [1] [2] [3]
    // [4] [5] [6] [7]
    
    double horizontal_ratio = size_ratios.size() > 0 ? size_ratios[0] : 1.0;
    double vertical_ratio = size_ratios.size() > 1 ? size_ratios[1] : 1.0;
    
    // Horizontal communications (within rows)
    for (int row = 0; row < 2; row++) {
        for (int col = 0; col < 3; col++) {
            int pos1 = row * 4 + col;
            int pos2 = row * 4 + col + 1;
            int gpu1 = mapping.mapping[pos1];
            int gpu2 = mapping.mapping[pos2];
            size_t transfer_size = static_cast<size_t>(base_size * horizontal_ratio);
            
            addBidirectionalLink(links, gpu1, gpu2, transfer_size);
        }
    }
    
    // Vertical communications (between rows)
    for (int col = 0; col < 4; col++) {
        int pos1 = col;      // upper row
        int pos2 = 4 + col;  // lower row
        int gpu1 = mapping.mapping[pos1];
        int gpu2 = mapping.mapping[pos2];
        size_t transfer_size = static_cast<size_t>(base_size * vertical_ratio);
        
        addBidirectionalLink(links, gpu1, gpu2, transfer_size);
    }
    
    return links;
}

std::vector<CommunicationLink> CommunicationPatterns::generateHalo4x2(
    const GPUMapping& mapping, 
    size_t base_size, 
    const std::vector<double>& size_ratios) {
    
    std::vector<CommunicationLink> links;
    
    // 4x2 grid halo exchange
    // Grid layout:
    // [0] [1]
    // [2] [3]
    // [4] [5]
    // [6] [7]
    
    double horizontal_ratio = size_ratios.size() > 0 ? size_ratios[0] : 1.0;
    double vertical_ratio = size_ratios.size() > 1 ? size_ratios[1] : 1.0;
    
    // Horizontal communications (within rows)
    for (int row = 0; row < 4; row++) {
        int pos1 = row * 2;
        int pos2 = row * 2 + 1;
        int gpu1 = mapping.mapping[pos1];
        int gpu2 = mapping.mapping[pos2];
        size_t transfer_size = static_cast<size_t>(base_size * horizontal_ratio);
        
        addBidirectionalLink(links, gpu1, gpu2, transfer_size);
    }
    
    // Vertical communications (between rows)
    for (int col = 0; col < 2; col++) {
        for (int row = 0; row < 3; row++) {
            int pos1 = row * 2 + col;
            int pos2 = (row + 1) * 2 + col;
            int gpu1 = mapping.mapping[pos1];
            int gpu2 = mapping.mapping[pos2];
            size_t transfer_size = static_cast<size_t>(base_size * vertical_ratio);
            
            addBidirectionalLink(links, gpu1, gpu2, transfer_size);
        }
    }
    
    return links;
}

std::vector<CommunicationLink> CommunicationPatterns::generateHalo2x2x2(
    const GPUMapping& mapping, 
    size_t base_size, 
    const std::vector<double>& size_ratios) {
    
    std::vector<CommunicationLink> links;
    
    // 2x2x2 cube halo exchange
    // Upper plane (z=0): [0] [1]    Lower plane (z=1): [4] [5]
    //                    [2] [3]                        [6] [7]
    
    double x_ratio = size_ratios.size() > 0 ? size_ratios[0] : 1.0;
    double y_ratio = size_ratios.size() > 1 ? size_ratios[1] : 1.0;
    double z_ratio = size_ratios.size() > 2 ? size_ratios[2] : 1.0;
    
    // X-direction communications (within rows on each plane)
    for (int z = 0; z < 2; z++) {
        for (int y = 0; y < 2; y++) {
            int pos1 = z * 4 + y * 2;
            int pos2 = z * 4 + y * 2 + 1;
            int gpu1 = mapping.mapping[pos1];
            int gpu2 = mapping.mapping[pos2];
            size_t transfer_size = static_cast<size_t>(base_size * x_ratio);
            
            addBidirectionalLink(links, gpu1, gpu2, transfer_size);
        }
    }
    
    // Y-direction communications (between rows on each plane)
    for (int z = 0; z < 2; z++) {
        for (int x = 0; x < 2; x++) {
            int pos1 = z * 4 + x;       // upper row
            int pos2 = z * 4 + 2 + x;   // lower row
            int gpu1 = mapping.mapping[pos1];
            int gpu2 = mapping.mapping[pos2];
            size_t transfer_size = static_cast<size_t>(base_size * y_ratio);
            
            addBidirectionalLink(links, gpu1, gpu2, transfer_size);
        }
    }
    
    // Z-direction communications (between planes)
    for (int y = 0; y < 2; y++) {
        for (int x = 0; x < 2; x++) {
            int pos1 = y * 2 + x;       // upper plane
            int pos2 = 4 + y * 2 + x;   // lower plane
            int gpu1 = mapping.mapping[pos1];
            int gpu2 = mapping.mapping[pos2];
            size_t transfer_size = static_cast<size_t>(base_size * z_ratio);
            
            addBidirectionalLink(links, gpu1, gpu2, transfer_size);
        }
    }
    
    return links;
}

std::vector<CommunicationLink> CommunicationPatterns::generatePatternLinks(
    CommunicationPattern pattern,
    const GPUMapping& mapping,
    size_t base_size,
    const std::vector<double>& size_ratios) {
    
    std::vector<double> ratios = size_ratios.empty() ? std::vector<double>{1.0} : size_ratios;
    
    switch (pattern) {
        case CommunicationPattern::LINEAR_CHAIN:
            return generateLinearChain(mapping, base_size, ratios);
        case CommunicationPattern::HALO_2X4:
            return generateHalo2x4(mapping, base_size, ratios);
        case CommunicationPattern::HALO_4X2:
            return generateHalo4x2(mapping, base_size, ratios);
        case CommunicationPattern::HALO_2X2X2:
            return generateHalo2x2x2(mapping, base_size, ratios);
        default:
            return {};
    }
}

std::vector<std::vector<double>> CommunicationPatterns::getTestSizeRatios(CommunicationPattern pattern) {
    std::vector<std::vector<double>> ratios;
    
    switch (pattern) {
        case CommunicationPattern::LINEAR_CHAIN:
            // Linear chain only has one ratio
            ratios.push_back({1.0});
            break;
            
        case CommunicationPattern::HALO_2X4:
        case CommunicationPattern::HALO_4X2:
            // 2D patterns: horizontal and vertical ratios (reduced for faster testing)
            ratios.push_back({1.0, 1.0});     // equal
            ratios.push_back({2.0, 1.0});     // horizontal heavy only
            break;
            
        case CommunicationPattern::HALO_2X2X2:
            // 3D patterns: x, y, z ratios (reduced for faster testing)
            ratios.push_back({1.0, 1.0, 1.0});   // equal
            ratios.push_back({2.0, 1.0, 1.0});   // x heavy only
            break;
    }
    
    return ratios;
}

void CommunicationPatterns::addBidirectionalLink(
    std::vector<CommunicationLink>& links,
    int gpu1, int gpu2, size_t size) {
    
    links.emplace_back(gpu1, gpu2, size);
    links.emplace_back(gpu2, gpu1, size);
}
