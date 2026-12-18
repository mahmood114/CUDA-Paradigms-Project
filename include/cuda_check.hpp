#ifndef CUDA_CHECK_HPP
#define CUDA_CHECK_HPP

#include <cstdio>
#include <cstdlib>

#include <cuda_runtime.h>

// Stops the program with the file, line, and CUDA's message if a runtime call fails.
#define CUDA_CHECK(call)                                                    \
    do {                                                                    \
        cudaError_t err__ = (call);                                         \
        if (err__ != cudaSuccess) {                                         \
            fprintf(stderr, "CUDA error %s:%d: %s\n", __FILE__, __LINE__,   \
                    cudaGetErrorString(err__));                             \
            exit(EXIT_FAILURE);                                             \
        }                                                                   \
    } while (0)

#endif
