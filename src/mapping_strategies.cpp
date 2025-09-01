#include "mapping_strategies.h"
#include <iostream>
#include <iomanip>

std::vector<GPUMapping> MappingStrategies::getLinearChainMappings() {
    std::vector<GPUMapping> mappings;
    
    // Default mapping: 0,1,2,3,4,5,6,7
    mappings.emplace_back(std::vector<int>{0,1,2,3,4,5,6,7}, 
                         MappingType::DEFAULT, "Linear Default");
    
    // Optimal mapping: 1,0,6,7,5,4,2,3
    mappings.emplace_back(std::vector<int>{1,0,6,7,5,4,2,3}, 
                         MappingType::OPTIMAL_HORIZONTAL, "Linear Optimal");
    
    return mappings;
}

std::vector<GPUMapping> MappingStrategies::getHalo2x4Mappings() {
    std::vector<GPUMapping> mappings;
    
    // Default mapping: 0,1,2,3,4,5,6,7 (2x4 grid)
    mappings.emplace_back(std::vector<int>{0,1,2,3,4,5,6,7}, 
                         MappingType::DEFAULT, "2x4 Default");
    
    // // Vertical optimal: 0,6,2,4,1,7,3,5
    mappings.emplace_back(std::vector<int>{0,6,2,4,1,7,3,5}, 
                         MappingType::OPTIMAL_VERTICAL, "2x4 Vertical Optimal");
    
    // Horizontal optimal: 0,1,2,3,6,7,4,5
    mappings.emplace_back(std::vector<int>{1,0,2,3,7,6,4,5}, 
                         MappingType::OPTIMAL_HORIZONTAL, "2x4 Optimal");
    
    return mappings;
}

std::vector<GPUMapping> MappingStrategies::getHalo4x2Mappings() {
    std::vector<GPUMapping> mappings;
    
    // Default mapping: 0,1,2,3,4,5,6,7 (4x2 grid)
    mappings.emplace_back(std::vector<int>{0,1,2,3,4,5,6,7}, 
                         MappingType::DEFAULT, "4x2 Default");
    
    // Vertical optimal: 0,6,1,7,2,4,3,5
    mappings.emplace_back(std::vector<int>{1,7,0,6,2,4,3,5}, 
                         MappingType::OPTIMAL_VERTICAL, "4x2 Horizontal Optimal");
    
    // Horizontal optimal: 0,1,6,7,2,3,4,5
    mappings.emplace_back(std::vector<int>{1,0,7,6,3,2,5,4}, 
                         MappingType::OPTIMAL_HORIZONTAL, "4x2 Optimal");
    
    return mappings;
}

std::vector<GPUMapping> MappingStrategies::getHalo2x2x2Mappings() {
    std::vector<GPUMapping> mappings;
    
    // Default mapping: 0,1,2,3,4,5,6,7 (2x2x2 cube)
    mappings.emplace_back(std::vector<int>{0,1,2,3,4,5,6,7}, 
                         MappingType::DEFAULT, "2x2x2 Default");
    
    // Vertical optimal: 0,6,2,4,1,7,3,5
    mappings.emplace_back(std::vector<int>{0,6,2,4,1,7,3,5}, 
                         MappingType::OPTIMAL_VERTICAL, "2x2x2 Vertical Optimal");
    
    // Horizontal optimal: 0,1,6,7,2,3,4,5
    mappings.emplace_back(std::vector<int>{0,1,6,7,2,3,4,5}, 
                         MappingType::OPTIMAL_HORIZONTAL, "2x2x2 Horizontal Optimal");
    
    // Horizontal-Vertical optimal: 0,6,1,7,2,4,3,5
    mappings.emplace_back(std::vector<int>{0,6,1,7,2,4,3,5}, 
                         MappingType::OPTIMAL_HORIZONTAL_VERTICAL, "2x2x2 Horizontal-Vertical Optimal");
    
    return mappings;
}

std::vector<GPUMapping> MappingStrategies::getAllMappingsForPattern(CommunicationPattern pattern) {
    switch (pattern) {
        case CommunicationPattern::LINEAR_CHAIN:
            return getLinearChainMappings();
        case CommunicationPattern::HALO_2X4:
            return getHalo2x4Mappings();
        case CommunicationPattern::HALO_4X2:
            return getHalo4x2Mappings();
        case CommunicationPattern::HALO_2X2X2:
            return getHalo2x2x2Mappings();
        default:
            return {};
    }
}

void MappingStrategies::printMapping(const GPUMapping& mapping, CommunicationPattern pattern) {
    std::cout << "\n=== " << mapping.name << " ===" << std::endl;
    std::cout << "Mapping Type: " << mappingTypeToString(mapping.type) << std::endl;
    std::cout << "Physical GPUs -> Virtual positions:" << std::endl;
    
    switch (pattern) {
        case CommunicationPattern::LINEAR_CHAIN:
            printLinearMapping(mapping.mapping);
            break;
        case CommunicationPattern::HALO_2X4:
            print2x4Mapping(mapping.mapping);
            break;
        case CommunicationPattern::HALO_4X2:
            print4x2Mapping(mapping.mapping);
            break;
        case CommunicationPattern::HALO_2X2X2:
            print2x2x2Mapping(mapping.mapping);
            break;
    }
    std::cout << std::endl;
}

void MappingStrategies::printLinearMapping(const std::vector<int>& mapping) {
    std::cout << "Linear chain: ";
    for (size_t i = 0; i < mapping.size(); i++) {
        if (i > 0) std::cout << " -> ";
        std::cout << mapping[i];
    }
    std::cout << std::endl;
}

void MappingStrategies::print2x4Mapping(const std::vector<int>& mapping) {
    std::cout << "2x4 Grid layout:" << std::endl;
    for (int row = 0; row < 2; row++) {
        std::cout << "Row " << row << ": ";
        for (int col = 0; col < 4; col++) {
            int pos = row * 4 + col;
            std::cout << std::setw(3) << mapping[pos];
        }
        std::cout << std::endl;
    }
}

void MappingStrategies::print4x2Mapping(const std::vector<int>& mapping) {
    std::cout << "4x2 Grid layout:" << std::endl;
    for (int row = 0; row < 4; row++) {
        std::cout << "Row " << row << ": ";
        for (int col = 0; col < 2; col++) {
            int pos = row * 2 + col;
            std::cout << std::setw(3) << mapping[pos];
        }
        std::cout << std::endl;
    }
}

void MappingStrategies::print2x2x2Mapping(const std::vector<int>& mapping) {
    std::cout << "2x2x2 Cube layout:" << std::endl;
    
    std::cout << "Upper plane (z=0):" << std::endl;
    for (int row = 0; row < 2; row++) {
        std::cout << "  Row " << row << ": ";
        for (int col = 0; col < 2; col++) {
            int pos = row * 2 + col;
            std::cout << std::setw(3) << mapping[pos];
        }
        std::cout << std::endl;
    }
    
    std::cout << "Lower plane (z=1):" << std::endl;
    for (int row = 0; row < 2; row++) {
        std::cout << "  Row " << row << ": ";
        for (int col = 0; col < 2; col++) {
            int pos = 4 + row * 2 + col;
            std::cout << std::setw(3) << mapping[pos];
        }
        std::cout << std::endl;
    }
}
