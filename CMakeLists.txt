cmake_minimum_required(VERSION 3.18)
project(cuda_image_encryption LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build with optimizations unless the user asked for something else,
# so the CPU timings later are not taken from a debug build.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Sequential (CPU) version of AES-128 in counter mode.
add_executable(encrypt_cpu
    src/sequential/main.cpp
    src/sequential/aes128.cpp
    src/sequential/encrypt_cpu.cpp
    src/sequential/image.cpp
)
target_include_directories(encrypt_cpu PRIVATE include)

if(MSVC)
    target_compile_options(encrypt_cpu PRIVATE /W4)
else()
    target_compile_options(encrypt_cpu PRIVATE -Wall -Wextra)
endif()
