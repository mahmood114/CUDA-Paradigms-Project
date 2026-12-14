# CUDA image encryption

CS521 Programming Paradigms course project, Kuwait University, Fall 2026/2027.

The project encrypts and decrypts images with **AES-128 in counter mode (CTR)**. A sequential version runs on the CPU. A CUDA version for NVIDIA GPUs will run the same cipher on the same images so the two can be timed against each other.

Right now the repository has the sequential version, `encrypt_cpu`. The CUDA version is the next step.

## How the cipher works

The image bytes are split into 16-byte blocks. Block `i` gets its own counter block: the 12-byte nonce followed by `i` as a 4-byte big-endian number. AES-128 encrypts that counter block with the key, and the 16 bytes that come out are XORed with the 16 image bytes. If the image size is not a multiple of 16, the last block uses only as many keystream bytes as it needs.

Decryption is the same operation: encrypting the same counters gives the same keystream, and XORing it again gives back the original bytes. No block depends on another block, which is why the cipher can run one block per GPU thread.

## Requirements

- A C++17 compiler: Visual Studio 2022 or later (Build Tools are enough) on Windows, or GCC / Clang on Linux.
- CMake 3.18 or later. Visual Studio Build Tools include CMake.
- No image library is needed. The programs read and write binary PPM (`P6`, color) and PGM (`P5`, grayscale) files, 8 bits per channel.

For the CUDA version (next step): an NVIDIA GPU and the CUDA Toolkit. It was developed with CUDA 13.4.

To convert a PNG or JPEG to PPM, use any image tool, for example ImageMagick: `magick input.png output.ppm`.

## Build

From the repository root:

```text
cmake -S . -B build
cmake --build build --config Release
```

The program ends up in `build/Release/encrypt_cpu.exe` with Visual Studio, or `build/encrypt_cpu` with Make or Ninja. The commands below use the Windows path. On Linux use `./build/encrypt_cpu` instead.

## Run

Check that AES and counter mode give the published answers:

```text
build\Release\encrypt_cpu.exe check
```

Encrypt the sample image, then decrypt it again:

```text
build\Release\encrypt_cpu.exe encrypt data\sample.ppm data\sample_encrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
build\Release\encrypt_cpu.exe decrypt data\sample_encrypted.ppm data\sample_decrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
```

The arguments are `encrypt|decrypt <input> <output> <key> <nonce>`:

- `key` is 16 bytes written as 32 hex digits.
- `nonce` is 12 bytes written as 24 hex digits. Never encrypt two different images with the same key and nonce: they would get the same keystream.

The encrypted file is a PPM of the same size, so it can be opened in an image viewer and looks like noise. The decrypted file is byte-for-byte the original image. On Windows, `fc /b data\sample.ppm data\sample_decrypted.ppm` confirms it; on Linux, `cmp`.

## Sample output

```text
> build\Release\encrypt_cpu.exe check
[PASS] AES-128 block, FIPS-197 C.1
[PASS] AES-128 counter mode, NIST SP 800-38A F.5.1
[PASS] encrypt then decrypt 1000 bytes gives the original back
All checks passed.

> build\Release\encrypt_cpu.exe encrypt data\sample.ppm data\sample_encrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
Encrypted data\sample.ppm (150 x 100, 3 channels, 45000 bytes) -> data\sample_encrypted.ppm

> build\Release\encrypt_cpu.exe decrypt data\sample_encrypted.ppm data\sample_decrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
Decrypted data\sample_encrypted.ppm (150 x 100, 3 channels, 45000 bytes) -> data\sample_decrypted.ppm

> fc /b data\sample.ppm data\sample_decrypted.ppm
FC: no differences encountered
```

A bad input stops before any encryption, with a message such as `error: the key must be exactly 32 hex digits (16 bytes)` or `error: data\x.ppm is truncated: expected 300 pixel bytes, found 100`.

## Layout

```text
CMakeLists.txt            builds encrypt_cpu
include/                  headers shared by the programs
  aes128.hpp              AES-128 key expansion and one-block encryption
  encrypt_cpu.hpp         counter-mode encrypt and decrypt on the CPU
  image.hpp               Image struct, PPM load and save
src/sequential/           the CPU version
  aes128.cpp              S-box, key schedule, and the ten AES rounds
  encrypt_cpu.cpp         counter blocks and the keystream XOR
  image.cpp               PPM reading and writing
  main.cpp                command line: check, encrypt, decrypt
data/sample.ppm           a small color test image (150 x 100)
explainers/               interactive pages that explain the ideas (open explainers/index.html)
report/                   literature surveys and, later, the LaTeX report
```
