#include "encrypt_cpu.hpp"
#include "aes128.hpp"

#include <cstring>

void make_counter_block(const uint8_t nonce[12], uint32_t index, uint8_t block[16])
{
    memcpy(block, nonce, 12);
    block[12] = (uint8_t)(index >> 24);
    block[13] = (uint8_t)(index >> 16);
    block[14] = (uint8_t)(index >> 8);
    block[15] = (uint8_t)index;
}

void encrypt_cpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12])
{
    // The key schedule is the same for every block, so it is done once here.
    uint8_t round_keys[176];
    expand_key(key, round_keys);

    size_t num_blocks = (length + 15) / 16;

    // Block b only needs the round keys, the nonce, and its own number b.
    // It never reads block b - 1. This loop is the naive sequential version;
    // the CUDA version gives each block to its own thread instead.
    // The block number is 32 bits, so this covers up to 64 GiB of data,
    // far more than any image load_ppm accepts.
    for (size_t b = 0; b < num_blocks; b++) {
        uint8_t counter[16];
        uint8_t keystream[16];
        make_counter_block(nonce, (uint32_t)b, counter);
        encrypt_block(round_keys, counter, keystream);

        // The last block can be shorter than 16 bytes. It uses only the
        // first part of its keystream.
        size_t start = b * 16;
        size_t count = length - start < 16 ? length - start : 16;
        for (size_t i = 0; i < count; i++) {
            out[start + i] = in[start + i] ^ keystream[i];
        }
    }
}

void decrypt_cpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12])
{
    encrypt_cpu(in, out, length, key, nonce);
}
