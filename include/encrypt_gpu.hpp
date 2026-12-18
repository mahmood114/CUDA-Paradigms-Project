#ifndef ENCRYPT_GPU_HPP
#define ENCRYPT_GPU_HPP

#include <cstddef>
#include <cstdint>

// Picks the GPU and copies the S-box to it. Call once, before encrypt_gpu.
// Exits with a message if no CUDA device is found.
void setup_gpu();

// AES-128 in counter mode on the GPU, one thread per 16-byte block.
// Same arguments and same output as encrypt_cpu: `in` and `out` hold `length`
// bytes and may be the same buffer, and `length` does not need to be a
// multiple of 16.
void encrypt_gpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12]);

// Same as encrypt_gpu: XORing the same keystream again undoes the encryption.
void decrypt_gpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12]);

// Allocates `length` bytes on the GPU. Exits with the image size and the free
// GPU memory if they do not fit. Free the buffer with cudaFree.
uint8_t *allocate_gpu_buffer(size_t length);

// encrypt_gpu on a GPU buffer the caller already allocated, so a benchmark
// can repeat it without timing cudaMalloc. `d_data` holds at least `length`
// bytes. Measured with CUDA events:
//   total_ms   key schedule, copy to the GPU, kernel, copy back (end-to-end)
//   kernel_ms  the kernel alone
void encrypt_gpu_timed(const uint8_t *in, uint8_t *out, uint8_t *d_data, size_t length,
                       const uint8_t key[16], const uint8_t nonce[12],
                       float *total_ms, float *kernel_ms);

#endif
