#ifndef MAPPING_STRATEGIES_H
#define MAPPING_STRATEGIES_H

#include "common.h"

class MappingStrategies {
public:
    static std::vector<GPUMapping> getLinearChainMappings();
    static std::vector<GPUMapping> getHalo2x4Mappings();
    static std::vector<GPUMapping> getHalo4x2Mappings();
    static std::vector<GPUMapping> getHalo2x2x2Mappings();
    
    static std::vector<GPUMapping> getAllMappingsForPattern(CommunicationPattern pattern);
    
    static void printMapping(const GPUMapping& mapping, CommunicationPattern pattern);
    
private:
    static void printLinearMapping(const std::vector<int>& mapping);
    static void print2x4Mapping(const std::vector<int>& mapping);
    static void print4x2Mapping(const std::vector<int>& mapping);
    static void print2x2x2Mapping(const std::vector<int>& mapping);
};

#endif // MAPPING_STRATEGIES_H
