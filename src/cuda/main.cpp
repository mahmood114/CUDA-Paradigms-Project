// encrypt_gpu: AES-128 counter-mode encryption of PPM/PGM images on an NVIDIA GPU.
//
//   encrypt_gpu check
//   encrypt_gpu encrypt <input.ppm> <output.ppm> <key: 32 hex> <nonce: 24 hex>
//   encrypt_gpu decrypt <input.ppm> <output.ppm> <key: 32 hex> <nonce: 24 hex>

#include "encrypt_cpu.hpp"
#include "encrypt_gpu.hpp"
#include "hex.hpp"
#include "image.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static void print_usage()
{
    printf("usage:\n");
    printf("  encrypt_gpu check\n");
    printf("  encrypt_gpu encrypt <input.ppm> <output.ppm> <key: 32 hex digits> <nonce: 24 hex digits>\n");
    printf("  encrypt_gpu decrypt <input.ppm> <output.ppm> <key: 32 hex digits> <nonce: 24 hex digits>\n");
}

// Encrypts the same `length` bytes on the CPU and on the GPU and compares them.
// encrypt_cpu already passes the FIPS-197 and NIST checks, so it is the reference.
static bool matches_cpu(size_t length, const uint8_t key[16], const uint8_t nonce[12])
{
    std::vector<uint8_t> original(length), on_cpu(length), on_gpu(length);
    for (size_t i = 0; i < length; i++) {
        original[i] = (uint8_t)(i * 7 + 3);
    }
    encrypt_cpu(original.data(), on_cpu.data(), length, key, nonce);
    encrypt_gpu(original.data(), on_gpu.data(), length, key, nonce);
    return on_gpu == on_cpu;
}

// Returns true only if all three checks pass.
static bool run_checks()
{
    bool all_passed = true;
    uint8_t key[16], nonce[12];
    parse_hex("2b7e151628aed2a6abf7158809cf4f3c", key, 16);
    parse_hex("f0f1f2f3f4f5f6f7f8f9fafb", nonce, 12);

    // 1. One full block, so the kernel takes its 16-byte load path.
    bool ok = matches_cpu(16, key, nonce);
    printf("[%s] GPU matches CPU on 16 bytes (one full block)\n", ok ? "PASS" : "FAIL");
    all_passed = all_passed && ok;

    // 2. 62 full blocks and one 8-byte block at the end.
    ok = matches_cpu(1000, key, nonce);
    printf("[%s] GPU matches CPU on 1000 bytes (short last block)\n", ok ? "PASS" : "FAIL");
    all_passed = all_passed && ok;

    // 3. Encrypt and decrypt on the GPU, in place, the way main uses it.
    size_t length = 1000;
    std::vector<uint8_t> original(length);
    for (size_t i = 0; i < length; i++) {
        original[i] = (uint8_t)(i * 7 + 3);
    }
    std::vector<uint8_t> data = original;
    encrypt_gpu(data.data(), data.data(), length, key, nonce);
    bool changed = data != original;
    decrypt_gpu(data.data(), data.data(), length, key, nonce);
    ok = changed && data == original;
    printf("[%s] GPU encrypt then decrypt %zu bytes gives the original back\n", ok ? "PASS" : "FAIL", length);
    all_passed = all_passed && ok;

    return all_passed;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "check") == 0) {
        setup_gpu();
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

    // The GPU is set up only after the arguments and the file are known to be good.
    setup_gpu();

    // Only the pixel bytes are encrypted; the header is written back unchanged.
    if (encrypting) {
        encrypt_gpu(image.pixels.data(), image.pixels.data(), image.pixels.size(), key, nonce);
    } else {
        decrypt_gpu(image.pixels.data(), image.pixels.data(), image.pixels.size(), key, nonce);
    }

    if (!save_ppm(output_path, image, error)) {
        fprintf(stderr, "error: %s\n", error.c_str());
        return 1;
    }

    printf("%s %s on the GPU (%d x %d, %d channel%s, %zu bytes) -> %s\n",
           encrypting ? "Encrypted" : "Decrypted", input_path,
           image.width, image.height, image.channels, image.channels == 1 ? "" : "s",
           image.pixels.size(), output_path);
    return 0;
}
