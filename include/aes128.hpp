#ifndef AES128_HPP
#define AES128_HPP

#include <cstdint>

// AES-128: 16-byte key, 16-byte blocks, 10 rounds (FIPS-197).
// Only the encrypt direction is needed, because counter mode decrypts
// by encrypting the same counters again.

// Turns the 16-byte key into 11 round keys, 176 bytes in total.
void expand_key(const uint8_t key[16], uint8_t round_keys[176]);

// Encrypts one 16-byte block with round keys from expand_key.
void encrypt_block(const uint8_t round_keys[176], const uint8_t in[16], uint8_t out[16]);

#endif
