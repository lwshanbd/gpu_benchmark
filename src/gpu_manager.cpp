#include "gpu_manager.h"
#include <iostream>
#include <iomanip>

GPUManager::GPUManager() {
    gpu_devices.resize(NUM_GPUS);
    for (int i = 0; i < NUM_GPUS; i++) {
        gpu_devices[i] = i;
    }
}

GPUManager::~GPUManager() {
    shutdown();
}

bool GPUManager::initialize() {
    int device_count;
    HIP_CHECK(hipGetDeviceCount(&device_count));
    
    if (device_count < NUM_GPUS) {
        std::cerr << "Error: Need " << NUM_GPUS << " GPUs, but only " << device_count << " available." << std::endl;
        return false;
    }
    
    std::cout << "Found " << device_count << " GPU devices" << std::endl;
    
    checkP2PCapability();
    
    if (!setupP2PAccess()) {
        std::cerr << "Error: Failed to setup P2P access" << std::endl;
        return false;
    }
    
    createStreams();
    
    std::cout << "GPU Manager initialized successfully" << std::endl;
    return true;
}

void GPUManager::shutdown() {
    destroyStreams();
    
    for (int i = 0; i < NUM_GPUS; i++) {
        for (int j = 0; j < NUM_GPUS; j++) {
            if (i != j && canAccessPeer(i, j)) {
                HIP_CHECK(hipSetDevice(i));
                HIP_CHECK(hipDeviceDisablePeerAccess(j));
            }
        }
    }
}

bool GPUManager::setupP2PAccess() {
    bool success = true;
    
    for (int i = 0; i < NUM_GPUS; i++) {
        HIP_CHECK(hipSetDevice(i));
        
        for (int j = 0; j < NUM_GPUS; j++) {
            if (i != j && canAccessPeer(i, j)) {
                hipError_t err = hipDeviceEnablePeerAccess(j, 0);
                if (err != hipSuccess && err != hipErrorPeerAccessAlreadyEnabled) {
                    std::cerr << "Warning: Could not enable P2P access from GPU " 
                              << i << " to GPU " << j << ": " << hipGetErrorString(err) << std::endl;
                    success = false;
                }
            }
        }
    }
    
    return success;
}

bool GPUManager::canAccessPeer(int src_gpu, int dst_gpu) const {
    auto it = p2p_capability.find(std::make_pair(src_gpu, dst_gpu));
    return (it != p2p_capability.end()) ? it->second : false;
}

void* GPUManager::allocateMemory(int gpu_id, size_t size) {
    void* ptr = nullptr;
    HIP_CHECK(hipSetDevice(gpu_id));
    HIP_CHECK(hipMalloc(&ptr, size));
    return ptr;
}

void GPUManager::freeMemory(void* ptr) {
    if (ptr) {
        HIP_CHECK(hipFree(ptr));
    }
}

hipStream_t GPUManager::getStream(int gpu_id, int stream_id) {
    if (gpu_id >= 0 && gpu_id < NUM_GPUS && 
        stream_id >= 0 && stream_id < STREAMS_PER_GPU) {
        return streams[gpu_id][stream_id];
    }
    return nullptr;
}

bool GPUManager::asyncMemcpy(void* dst, void* src, size_t size, int dst_gpu, int src_gpu, hipStream_t stream) {
    hipError_t err = hipMemcpyAsync(dst, src, size, hipMemcpyDeviceToDevice, stream);
    if (err != hipSuccess) {
        std::cerr << "Error in async memcpy from GPU " << src_gpu << " to GPU " 
                  << dst_gpu << ": " << hipGetErrorString(err) << std::endl;
        return false;
    }
    return true;
}

bool GPUManager::synchronizeStream(hipStream_t stream) {
    hipError_t err = hipStreamSynchronize(stream);
    if (err != hipSuccess) {
        std::cerr << "Error synchronizing stream: " << hipGetErrorString(err) << std::endl;
        return false;
    }
    return true;
}

bool GPUManager::synchronizeAllStreams() {
    for (int i = 0; i < NUM_GPUS; i++) {
        for (int j = 0; j < STREAMS_PER_GPU; j++) {
            if (!synchronizeStream(streams[i][j])) {
                return false;
            }
        }
    }
    return true;
}

void GPUManager::printTopology() const {
    std::cout << "\nGPU P2P Capability Matrix:" << std::endl;
    std::cout << "    ";
    for (int j = 0; j < NUM_GPUS; j++) {
        std::cout << std::setw(4) << j;
    }
    std::cout << std::endl;
    
    for (int i = 0; i < NUM_GPUS; i++) {
        std::cout << std::setw(2) << i << ": ";
        for (int j = 0; j < NUM_GPUS; j++) {
            if (i == j) {
                std::cout << std::setw(4) << "X";
            } else {
                std::cout << std::setw(4) << (canAccessPeer(i, j) ? "Y" : "N");
            }
        }
        std::cout << std::endl;
    }
    std::cout << std::endl;
}

void GPUManager::checkP2PCapability() {
    for (int i = 0; i < NUM_GPUS; i++) {
        for (int j = 0; j < NUM_GPUS; j++) {
            if (i != j) {
                int can_access = 0;
                HIP_CHECK(hipDeviceCanAccessPeer(&can_access, i, j));
                p2p_capability[std::make_pair(i, j)] = (can_access == 1);
            }
        }
    }
}

void GPUManager::createStreams() {
    streams.resize(NUM_GPUS);
    for (int i = 0; i < NUM_GPUS; i++) {
        streams[i].resize(STREAMS_PER_GPU);
        HIP_CHECK(hipSetDevice(i));
        for (int j = 0; j < STREAMS_PER_GPU; j++) {
            HIP_CHECK(hipStreamCreate(&streams[i][j]));
        }
    }
}

void GPUManager::destroyStreams() {
    for (int i = 0; i < NUM_GPUS && i < streams.size(); i++) {
        HIP_CHECK(hipSetDevice(i));
        for (int j = 0; j < streams[i].size(); j++) {
            if (streams[i][j]) {
                HIP_CHECK(hipStreamDestroy(streams[i][j]));
            }
        }
        streams[i].clear();
    }
    streams.clear();
}
