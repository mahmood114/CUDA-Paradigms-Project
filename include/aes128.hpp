#ifndef AES128_HPP
#define AES128_HPP

#include <cstdint>
#include <cstring>

// AES-128: 16-byte key, 16-byte blocks, 10 rounds (FIPS-197).
// Only the encrypt direction is needed, because counter mode decrypts
// by encrypting the same counters again.

// The round functions below are compiled twice by nvcc: once for the CPU and
// once for the GPU, so encrypt_cpu and the CUDA kernel run the same code.
// The normal C++ compiler does not know __host__ __device__, so for it the
// macro is empty and these are ordinary inline functions.
#if defined(__CUDACC__)
#define AES_HD __host__ __device__
#else
#define AES_HD
#endif

// The AES S-box (FIPS-197, figure 7), defined once in src/common/aes128.cpp.
// The GPU code copies these 256 bytes to device memory.
extern const uint8_t sbox[256];

// Turns the 16-byte key into 11 round keys, 176 bytes in total.
// Runs on the CPU only; the GPU gets a copy of the result.
void expand_key(const uint8_t key[16], uint8_t round_keys[176]);

// Multiply by 2 in GF(2^8). If the top bit falls off, reduce by the AES polynomial (0x11b).
AES_HD inline uint8_t xtime(uint8_t a)
{
    return (uint8_t)((a << 1) ^ ((a & 0x80) ? 0x1b : 0x00));
}

// The state is 4x4 bytes stored column by column, the same order as the input:
// byte (row r, column c) is state[r + 4 * c].

AES_HD inline void add_round_key(uint8_t state[16], const uint8_t *round_key)
{
    for (int i = 0; i < 16; i++) {
        state[i] ^= round_key[i];
    }
}

// `table` is the S-box: the host array on the CPU, the device copy on the GPU.
AES_HD inline void sub_bytes(uint8_t state[16], const uint8_t *table)
{
    for (int i = 0; i < 16; i++) {
        state[i] = table[state[i]];
    }
}

// Row r is rotated left by r places.
AES_HD inline void shift_rows(uint8_t state[16])
{
    uint8_t temp[16];
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            temp[r + 4 * c] = state[r + 4 * ((c + r) % 4)];
        }
    }
    memcpy(state, temp, 16);
}

// Each column is multiplied by the fixed matrix [2 3 1 1; 1 2 3 1; 1 1 2 3; 3 1 1 2].
// Multiplying by 3 is xtime(a) ^ a.
AES_HD inline void mix_columns(uint8_t state[16])
{
    for (int c = 0; c < 4; c++) {
        uint8_t a0 = state[4 * c];
        uint8_t a1 = state[4 * c + 1];
        uint8_t a2 = state[4 * c + 2];
        uint8_t a3 = state[4 * c + 3];

        state[4 * c]     = xtime(a0) ^ (xtime(a1) ^ a1) ^ a2 ^ a3;
        state[4 * c + 1] = a0 ^ xtime(a1) ^ (xtime(a2) ^ a2) ^ a3;
        state[4 * c + 2] = a0 ^ a1 ^ xtime(a2) ^ (xtime(a3) ^ a3);
        state[4 * c + 3] = (xtime(a0) ^ a0) ^ a1 ^ a2 ^ xtime(a3);
    }
}

// Encrypts one 16-byte block with round keys from expand_key.
// The caller passes the round keys and the S-box, so the same function works
// with host arrays on the CPU and with their device copies on the GPU.
AES_HD inline void encrypt_block(const uint8_t *round_keys, const uint8_t *s_box,
                                 const uint8_t in[16], uint8_t out[16])
{
    uint8_t state[16];
    memcpy(state, in, 16);

    add_round_key(state, round_keys);

    // Rounds 1 to 9 use all four steps.
    for (int round = 1; round < 10; round++) {
        sub_bytes(state, s_box);
        shift_rows(state);
        mix_columns(state);
        add_round_key(state, round_keys + 16 * round);
    }

    // The last round has no MixColumns.
    sub_bytes(state, s_box);
    shift_rows(state);
    add_round_key(state, round_keys + 160);

    memcpy(out, state, 16);
}

// Counter block for block number `index`: the 12-byte nonce, then the
// index as a 4-byte big-endian number. The CPU loop and the CUDA kernel
// both build their counters with this function.
AES_HD inline void make_counter_block(const uint8_t nonce[12], uint32_t index, uint8_t block[16])
{
    memcpy(block, nonce, 12);
    block[12] = (uint8_t)(index >> 24);
    block[13] = (uint8_t)(index >> 16);
    block[14] = (uint8_t)(index >> 8);
    block[15] = (uint8_t)index;
}

#endif
