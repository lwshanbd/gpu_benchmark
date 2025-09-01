cmake_minimum_required(VERSION 3.16)

# Set compiler to hipcc before project declaration
if(NOT CMAKE_CXX_COMPILER)
    set(CMAKE_CXX_COMPILER hipcc)
endif()

project(gpu_benchmark LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find HIP package
find_package(HIP REQUIRED)

# Find Threads package for pthread
find_package(Threads REQUIRED)

set(SOURCES
    src/gpu_manager.cpp
    src/mapping_strategies.cpp
    src/communication_patterns.cpp
    src/benchmark_tests.cpp
    src/results_analyzer.cpp
    src/main.cpp
)

set(HEADERS
    include/gpu_manager.h
    include/mapping_strategies.h
    include/communication_patterns.h
    include/benchmark_tests.h
    include/results_analyzer.h
    include/common.h
)

include_directories(include)

add_executable(gpu_benchmark ${SOURCES} ${HEADERS})

# Link HIP libraries and threads
target_link_libraries(gpu_benchmark 
    hip::host 
    Threads::Threads
)

# Set HIP compilation properties
set_target_properties(gpu_benchmark PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
)
