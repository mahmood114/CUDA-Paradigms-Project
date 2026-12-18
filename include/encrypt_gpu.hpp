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

#endif
