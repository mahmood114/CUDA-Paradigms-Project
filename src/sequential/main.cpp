// encrypt_cpu: sequential AES-128 counter-mode encryption of PPM/PGM images.
//
//   encrypt_cpu check
//   encrypt_cpu encrypt <input.ppm> <output.ppm> <key: 32 hex> <nonce: 24 hex>
//   encrypt_cpu decrypt <input.ppm> <output.ppm> <key: 32 hex> <nonce: 24 hex>

#include "aes128.hpp"
#include "encrypt_cpu.hpp"
#include "image.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static void print_usage()
{
    printf("usage:\n");
    printf("  encrypt_cpu check\n");
    printf("  encrypt_cpu encrypt <input.ppm> <output.ppm> <key: 32 hex digits> <nonce: 24 hex digits>\n");
    printf("  encrypt_cpu decrypt <input.ppm> <output.ppm> <key: 32 hex digits> <nonce: 24 hex digits>\n");
}

// Reads exactly num_bytes bytes written as 2 * num_bytes hex digits.
static bool parse_hex(const std::string &text, uint8_t *out, size_t num_bytes)
{
    if (text.size() != 2 * num_bytes) {
        return false;
    }
    for (size_t i = 0; i < num_bytes; i++) {
        char pair[3] = { text[2 * i], text[2 * i + 1], '\0' };
        if (!isxdigit((unsigned char)pair[0]) || !isxdigit((unsigned char)pair[1])) {
            return false;
        }
        out[i] = (uint8_t)strtoul(pair, nullptr, 16);
    }
    return true;
}

// Known answers from the standards, plus a round trip on an odd length.
// Returns true only if all three pass.
static bool run_checks()
{
    bool all_passed = true;

    // 1. FIPS-197 appendix C.1: one AES-128 block.
    uint8_t key[16], plain[16], expected[16], result[16], round_keys[176];
    parse_hex("000102030405060708090a0b0c0d0e0f", key, 16);
    parse_hex("00112233445566778899aabbccddeeff", plain, 16);
    parse_hex("69c4e0d86a7b0430d8cdb78070b4c55a", expected, 16);
    expand_key(key, round_keys);
    encrypt_block(round_keys, plain, result);
    bool ok = memcmp(result, expected, 16) == 0;
    printf("[%s] AES-128 block, FIPS-197 C.1\n", ok ? "PASS" : "FAIL");
    all_passed = all_passed && ok;

    // 2. NIST SP 800-38A F.5.1: first block of CTR-AES128.
    // Its initial counter f0f1...feff is our layout with nonce f0..fb and
    // block number 0xfcfdfeff, so this also checks the big-endian counter.
    uint8_t nonce[12], counter[16], keystream[16];
    parse_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    parse_hex("f0f1f2f3f4f5f6f7f8f9fafb", nonce, 12);
    parse_hex("6bc1bee22e409f96e93d7e117393172a", plain, 16);
    parse_hex("874d6191b620e3261bef6864990db6ce", expected, 16);
    expand_key(key, round_keys);
    make_counter_block(nonce, 0xfcfdfeffu, counter);
    encrypt_block(round_keys, counter, keystream);
    for (int i = 0; i < 16; i++) {
        result[i] = plain[i] ^ keystream[i];
    }
    ok = memcmp(result, expected, 16) == 0;
    printf("[%s] AES-128 counter mode, NIST SP 800-38A F.5.1\n", ok ? "PASS" : "FAIL");
    all_passed = all_passed && ok;

    // 3. Encrypt and decrypt 1000 bytes (62 full blocks and one 8-byte block).
    size_t length = 1000;
    std::vector<uint8_t> original(length), encrypted(length), decrypted(length);
    for (size_t i = 0; i < length; i++) {
        original[i] = (uint8_t)(i * 7 + 3);
    }
    encrypt_cpu(original.data(), encrypted.data(), length, key, nonce);
    decrypt_cpu(encrypted.data(), decrypted.data(), length, key, nonce);
    ok = encrypted != original && decrypted == original;
    printf("[%s] encrypt then decrypt %zu bytes gives the original back\n", ok ? "PASS" : "FAIL", length);
    all_passed = all_passed && ok;

    return all_passed;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "check") == 0) {
        bool passed = run_checks();
        printf(passed ? "All checks passed.\n" : "Some checks FAILED.\n");
        return passed ? 0 : 1;
    }

    if (argc != 6 || (strcmp(argv[1], "encrypt") != 0 && strcmp(argv[1], "decrypt") != 0)) {
        print_usage();
        return 1;
    }
    bool encrypting = strcmp(argv[1], "encrypt") == 0;
    const char *input_path = argv[2];
    const char *output_path = argv[3];

    uint8_t key[16], nonce[12];
    if (!parse_hex(argv[4], key, 16)) {
        fprintf(stderr, "error: the key must be exactly 32 hex digits (16 bytes)\n");
        return 1;
    }
    if (!parse_hex(argv[5], nonce, 12)) {
        fprintf(stderr, "error: the nonce must be exactly 24 hex digits (12 bytes)\n");
        return 1;
    }

    Image image;
    std::string error;
    if (!load_ppm(input_path, image, error)) {
        fprintf(stderr, "error: %s\n", error.c_str());
        return 1;
    }

    // The cipher works on the raw pixel bytes; the header (size, channels)
    // is written back unchanged so the output is still a valid image.
    if (encrypting) {
        encrypt_cpu(image.pixels.data(), image.pixels.data(), image.pixels.size(), key, nonce);
    } else {
        decrypt_cpu(image.pixels.data(), image.pixels.data(), image.pixels.size(), key, nonce);
    }

    if (!save_ppm(output_path, image, error)) {
        fprintf(stderr, "error: %s\n", error.c_str());
        return 1;
    }

    printf("%s %s (%d x %d, %d channel%s, %zu bytes) -> %s\n",
           encrypting ? "Encrypted" : "Decrypted", input_path,
           image.width, image.height, image.channels, image.channels == 1 ? "" : "s",
           image.pixels.size(), output_path);
    return 0;
}
