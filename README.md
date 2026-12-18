# CUDA image encryption

CS521 Programming Paradigms course project, Kuwait University, Fall 2026/2027.

The project encrypts and decrypts images with **AES-128 in counter mode (CTR)**. There are two programs that run the same cipher on the same images:

- `encrypt_cpu`, the sequential version, encrypts one 16-byte block after another on the CPU.
- `encrypt_gpu`, the CUDA version, gives each 16-byte block to its own GPU thread.

Both produce the same bytes for the same key and nonce. A third program, `compare`, times the two against each other.

## How the cipher works

The image bytes are split into 16-byte blocks. Block `i` gets its own counter block: the 12-byte nonce followed by `i` as a 4-byte big-endian number. AES-128 encrypts that counter block with the key, and the 16 bytes that come out are XORed with the 16 image bytes. If the image size is not a multiple of 16, the last block uses only as many keystream bytes as it needs.

Decryption is the same operation: encrypting the same counters gives the same keystream, and XORing it again gives back the original bytes. No block depends on another block, which is why the cipher can run one block per GPU thread.

The AES rounds are written once, in `include/aes128.hpp`, and compiled for both the CPU and the GPU. The CPU program calls them in a loop; the CUDA kernel calls them once per thread.

## Requirements

- An NVIDIA GPU and the [CUDA Toolkit](https://developer.nvidia.com/cuda-downloads). The project was developed with CUDA 13.4.
- An NVIDIA driver that is new enough for that toolkit. Run `nvidia-smi`: the `CUDA Version` in its top line must be at least the toolkit version (13.4 or later for CUDA 13.4). If it is lower, `encrypt_gpu` stops with `error: the NVIDIA driver is too old for the CUDA toolkit this program was built with`. Update the driver from [nvidia.com/drivers](https://www.nvidia.com/drivers).
- A C++17 compiler that the toolkit supports: Visual Studio 2022 or later (Build Tools are enough) on Windows, or GCC on Linux.
- CMake 3.24 or later and Ninja. Visual Studio Build Tools include both.
- No image library is needed. The programs read and write binary PPM (`P6`, color) and PGM (`P5`, grayscale) files, 8 bits per channel.

To convert a PNG or JPEG to PPM, use any image tool, for example ImageMagick: `magick input.png output.ppm`.

## Build

On Windows, open the **x64 Native Tools Command Prompt for VS** (it puts the compiler, CMake, and Ninja on the path), go to the repository root, and run:

```text
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

On Linux, the same two commands work from a normal terminal (drop `-G Ninja` to use Make).

This builds all three programs: `build\encrypt_cpu.exe`, `build\encrypt_gpu.exe`, and `build\compare.exe` on Windows (`build/encrypt_cpu` and so on, without `.exe`, on Linux). The commands below use the Windows paths.

The GPU code is compiled for the GPU in the machine that builds it. To build for another card, add its compute capability to the first command, for example `-DCMAKE_CUDA_ARCHITECTURES=86` for an RTX 30-series GPU.

## Run

Both programs take the same commands. First check that each one gives the right answers:

```text
build\encrypt_cpu.exe check
build\encrypt_gpu.exe check
```

`encrypt_cpu check` compares AES and counter mode with the published FIPS-197 and NIST answers. `encrypt_gpu check` compares the GPU output with `encrypt_cpu` on the same bytes, including a buffer whose length is not a multiple of 16.

Encrypt the sample image on the GPU, then decrypt it again:

```text
build\encrypt_gpu.exe encrypt data\sample.ppm data\sample_encrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
build\encrypt_gpu.exe decrypt data\sample_encrypted.ppm data\sample_decrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
```

Use `encrypt_cpu.exe` with the same arguments for the CPU version.

The arguments are `encrypt|decrypt <input> <output> <key> <nonce>`:

- `key` is 16 bytes written as 32 hex digits.
- `nonce` is 12 bytes written as 24 hex digits. Never encrypt two different images with the same key and nonce: they would get the same keystream.

The encrypted file is a PPM of the same size, so it can be opened in an image viewer and looks like noise. The decrypted file is byte-for-byte the original image. On Windows, `fc /b data\sample.ppm data\sample_decrypted.ppm` confirms it; on Linux, `cmp`. Encrypting with `encrypt_cpu` and `encrypt_gpu` gives identical files, which `fc /b` also confirms.

## Sample output

```text
> build\encrypt_cpu.exe check
[PASS] AES-128 block, FIPS-197 C.1
[PASS] AES-128 counter mode, NIST SP 800-38A F.5.1
[PASS] encrypt then decrypt 1000 bytes gives the original back
All checks passed.

> build\encrypt_gpu.exe check
[PASS] GPU matches CPU on 16 bytes (one full block)
[PASS] GPU matches CPU on 1000 bytes (short last block)
[PASS] GPU encrypt then decrypt 1000 bytes gives the original back
All checks passed.

> build\encrypt_gpu.exe encrypt data\sample.ppm data\sample_encrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
Encrypted data\sample.ppm on the GPU (150 x 100, 3 channels, 45000 bytes) -> data\sample_encrypted.ppm

> build\encrypt_gpu.exe decrypt data\sample_encrypted.ppm data\sample_decrypted.ppm 2b7e151628aed2a6abf7158809cf4f3c 000102030405060708090a0b
Decrypted data\sample_encrypted.ppm on the GPU (150 x 100, 3 channels, 45000 bytes) -> data\sample_decrypted.ppm

> fc /b data\sample.ppm data\sample_decrypted.ppm
FC: no differences encountered
```

A bad input stops before any encryption, with a message such as `error: the key must be exactly 32 hex digits (16 bytes)` or `error: data\x.ppm is truncated: expected 300 pixel bytes, found 100`.

## Compare CPU and GPU times

```text
build\compare.exe
build\compare.exe data\sample.ppm
```

`compare` encrypts the same bytes with `encrypt_cpu` and with the GPU and prints the times and the speedup. With no arguments it uses three images it makes in memory: 512 x 512, 1920 x 1080, and at least 4096 x 4096 (larger on a GPU with a big L2 cache), all color. Each PPM/PGM file given on the command line is added as another row.

For each image it does one untimed warm-up run, then 10 timed runs, and prints the median with the fastest and slowest run:

- **CPU**: the cipher only. Images are loaded before the clock starts.
- **GPU end-to-end**: key schedule, copy to the GPU, kernel, and copy back, timed with CUDA events. The speedup is CPU time divided by this time.
- **GPU kernel only**: the kernel alone, for reference. It is not used for the speedup.

After every GPU run the output is compared with the CPU output byte for byte, and the GPU output is decrypted again to check that it gives the original image. A failed check prints `FAIL` and no speedup, and `compare` exits with code 1.

The report is also saved as `results\timings-YYYYMMDD-HHMMSS.txt`. Close other GPU programs (games, training jobs) while it runs, so they do not slow the GPU down.

Sample output (RTX 3080 Laptop GPU, CUDA 13.4, Release build):

```text
> build\compare.exe data\sample.ppm
...
Summary (medians; speedup = CPU / GPU end-to-end)
image                  size                    bytes       CPU ms   GPU e2e ms    kernel ms   speedup
small (synthetic)      512x512x3              786432       12.909        0.764        0.258     16.9x
medium (synthetic)     1920x1080x3           6220800      105.247        4.288        1.753     24.5x
large (synthetic)      4096x4096x3          50331648      786.077       29.044       10.076     27.1x
data\sample.ppm        150x100x3               45000        0.669        0.112        0.050      6.0x
```

## Layout

```text
CMakeLists.txt            builds encrypt_cpu, encrypt_gpu, and compare
include/                  headers shared by the programs
  aes128.hpp              AES-128 rounds and counter blocks, compiled for both CPU and GPU
  encrypt_cpu.hpp         counter-mode encrypt and decrypt on the CPU
  encrypt_gpu.hpp         counter-mode encrypt and decrypt on the GPU
  cuda_check.hpp          CUDA_CHECK, which stops on any CUDA error
  hex.hpp                 reads the key and nonce from hex digits
  image.hpp               Image struct, PPM load and save
src/common/               code both programs use
  aes128.cpp              S-box and key schedule
  image.cpp               PPM reading and writing
src/sequential/           the CPU version
  encrypt_cpu.cpp         the block loop and the keystream XOR
  main.cpp                command line: check, encrypt, decrypt
src/cuda/                 the GPU version
  encrypt_gpu.cu          the kernel (one thread per block) and the copies to and from the GPU
  main.cpp                command line: check, encrypt, decrypt
src/benchmark/
  main.cu                 compare: times the CPU and GPU versions on the same images
results/                  timing reports written by compare
data/sample.ppm           a small color test image (150 x 100)
explainers/               interactive pages that explain the ideas (open explainers/index.html)
report/                   literature surveys and, later, the LaTeX report
```
