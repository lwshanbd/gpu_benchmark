#ifndef GPU_MANAGER_H
#define GPU_MANAGER_H

#include "common.h"
#include <map>

class GPUManager {
private:
    std::vector<int> gpu_devices;
    std::map<std::pair<int, int>, bool> p2p_capability;
    std::vector<std::vector<hipStream_t>> streams;  // Multiple streams per GPU
    
public:
    GPUManager();
    ~GPUManager();
    
    bool initialize();
    void shutdown();
    
    bool setupP2PAccess();
    bool canAccessPeer(int src_gpu, int dst_gpu) const;
    
    void* allocateMemory(int gpu_id, size_t size);
    void freeMemory(void* ptr);
    
    hipStream_t getStream(int gpu_id, int stream_id = 0);
    
    bool asyncMemcpy(void* dst, void* src, size_t size, int dst_gpu, int src_gpu, hipStream_t stream);
    bool synchronizeStream(hipStream_t stream);
    bool synchronizeAllStreams();
    
    void printTopology() const;
    int getNumGPUs() const { return NUM_GPUS; }
    
private:
    void checkP2PCapability();
    void createStreams();
    void destroyStreams();
};

#endif // GPU_MANAGER_H
