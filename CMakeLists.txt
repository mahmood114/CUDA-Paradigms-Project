cmake_minimum_required(VERSION 3.24)

# Compile the GPU code for the GPU in this machine. To build for another
# card, pass its compute capability, for example -DCMAKE_CUDA_ARCHITECTURES=86.
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
    set(CMAKE_CUDA_ARCHITECTURES native)
endif()

# Build with optimizations unless the user asked for something else, so the
# timings later are not taken from a debug build. This has to come before
# project(), because with MSVC project() would otherwise pick Debug.
if(NOT DEFINED CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type")
endif()

project(cuda_image_encryption LANGUAGES CXX CUDA)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 17)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

# Used by both programs: the S-box, the key schedule, and PPM load and save.
set(COMMON_SOURCES
    src/common/aes128.cpp
    src/common/image.cpp
)

# Sequential (CPU) version of AES-128 in counter mode.
add_executable(encrypt_cpu
    src/sequential/main.cpp
    src/sequential/encrypt_cpu.cpp
    ${COMMON_SOURCES}
)

# CUDA version. It also links encrypt_cpu.cpp, because `check` compares the
# GPU output with the CPU version on the same bytes.
add_executable(encrypt_gpu
    src/cuda/main.cpp
    src/cuda/encrypt_gpu.cu
    src/sequential/encrypt_cpu.cpp
    ${COMMON_SOURCES}
)

# Times encrypt_cpu against encrypt_gpu on the same images. It calls the
# cipher functions directly, so program start-up and file I/O are not timed.
add_executable(compare
    src/benchmark/main.cu
    src/cuda/encrypt_gpu.cu
    src/sequential/encrypt_cpu.cpp
    ${COMMON_SOURCES}
)

foreach(target encrypt_cpu encrypt_gpu compare)
    target_include_directories(${target} PRIVATE include)
    if(MSVC)
        target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
    else()
        target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-Wall -Wextra>)
    endif()
endforeach()
