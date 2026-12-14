#ifndef ENCRYPT_CPU_HPP
#define ENCRYPT_CPU_HPP

#include <cstddef>
#include <cstdint>

// Counter block for block number `index`: the 12-byte nonce, then the
// index as a 4-byte big-endian number.
void make_counter_block(const uint8_t nonce[12], uint32_t index, uint8_t block[16]);

// AES-128 in counter mode on the CPU, one block after another.
// `in` and `out` hold `length` bytes and may be the same buffer.
// `length` does not need to be a multiple of 16.
void encrypt_cpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12]);

// Same as encrypt_cpu: XORing the same keystream again undoes the encryption.
void decrypt_cpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12]);

#endif
