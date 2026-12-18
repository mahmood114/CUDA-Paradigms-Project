#include "encrypt_gpu.hpp"
#include "aes128.hpp"
#include "cuda_check.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// 256 threads per block: a multiple of the 32-thread warp.
static const int block_size = 256;

// Device copies of the S-box and the round keys. The kernel only reads them,
// so they go in constant memory, which is cached on the GPU.
__constant__ uint8_t d_sbox[256];
__constant__ uint8_t d_round_keys[176];

// A plain array cannot be a kernel argument, so the nonce is wrapped in a
// struct and passed by value. It then needs no device buffer of its own.
struct Nonce {
    uint8_t bytes[12];
};

// One thread per 16-byte block. Thread b builds counter block b, encrypts it
// with the same encrypt_block as the CPU, and XORs the keystream into bytes
// 16*b to 16*b + 15. No thread reads another thread's block, so the threads
// can run in any order.
__global__ void ctr_kernel(uint8_t *data, size_t length, Nonce nonce)
{
    size_t b = (size_t)blockIdx.x * blockDim.x + threadIdx.x;
    size_t num_blocks = (length + 15) / 16;
    if (b >= num_blocks) {
        return;
    }

    uint8_t counter[16];
    uint8_t keystream[16];
    make_counter_block(nonce.bytes, (uint32_t)b, counter);
    encrypt_block(d_round_keys, d_sbox, counter, keystream);

    size_t start = b * 16;
    if (start + 16 <= length) {
        // A full block is one 16-byte load and one 16-byte store. Thread b uses
        // chunk b, so the threads of a warp read 512 neighbouring bytes.
        uint4 *chunks = (uint4 *)data;
        uint4 chunk = chunks[b];
        uint4 ks;
        memcpy(&ks, keystream, 16);
        chunk.x ^= ks.x;
        chunk.y ^= ks.y;
        chunk.z ^= ks.z;
        chunk.w ^= ks.w;
        chunks[b] = chunk;
    } else {
        // The last block can be shorter than 16 bytes. Only that thread gets
        // here, and it must not touch memory past `length`.
        for (size_t i = 0; start + i < length; i++) {
            data[start + i] ^= keystream[i];
        }
    }
}

void setup_gpu()
{
    int device_count = 0;
    cudaError_t err = cudaGetDeviceCount(&device_count);
    if (err == cudaErrorInsufficientDriver) {
        // CUDA cannot even name the error in this case, so say it here.
        fprintf(stderr, "error: the NVIDIA driver is too old for the CUDA toolkit this program was built with\n");
        exit(EXIT_FAILURE);
    }
    if (err != cudaSuccess || device_count == 0) {
        fprintf(stderr, "error: no CUDA device was found (CUDA error code %d)\n", (int)err);
        exit(EXIT_FAILURE);
    }
    CUDA_CHECK(cudaSetDevice(0));

    // The S-box never changes, so it is copied once for the whole run.
    CUDA_CHECK(cudaMemcpyToSymbol(d_sbox, sbox, 256));
}

uint8_t *allocate_gpu_buffer(size_t length)
{
    uint8_t *d_data = nullptr;
    cudaError_t err = cudaMalloc(&d_data, length);
    if (err != cudaSuccess) {
        size_t free_bytes = 0;
        size_t total_bytes = 0;
        cudaMemGetInfo(&free_bytes, &total_bytes);
        fprintf(stderr, "error: the image needs %zu bytes on the GPU, but only %zu bytes are free\n",
                length, free_bytes);
        exit(EXIT_FAILURE);
    }
    return d_data;
}

void encrypt_gpu_timed(const uint8_t *in, uint8_t *out, uint8_t *d_data, size_t length,
                       const uint8_t key[16], const uint8_t nonce[12],
                       float *total_ms, float *kernel_ms)
{
    *total_ms = 0.0f;
    *kernel_ms = 0.0f;
    if (length == 0) {
        return;
    }

    // Events are created before the clock starts, so creating them is not timed.
    cudaEvent_t start, kernel_start, kernel_stop, stop;
    CUDA_CHECK(cudaEventCreate(&start));
    CUDA_CHECK(cudaEventCreate(&kernel_start));
    CUDA_CHECK(cudaEventCreate(&kernel_stop));
    CUDA_CHECK(cudaEventCreate(&stop));

    CUDA_CHECK(cudaEventRecord(start, 0));

    // The key schedule is the same for every block, so the CPU does it once
    // and the GPU gets the 176 bytes. encrypt_cpu also does it inside its
    // timing, so both sides pay for it.
    uint8_t round_keys[176];
    expand_key(key, round_keys);
    CUDA_CHECK(cudaMemcpyToSymbol(d_round_keys, round_keys, 176));

    // One copy to the GPU, one kernel that works in place, one copy back.
    CUDA_CHECK(cudaMemcpy(d_data, in, length, cudaMemcpyHostToDevice));

    Nonce nonce_arg;
    memcpy(nonce_arg.bytes, nonce, 12);
    size_t num_blocks = (length + 15) / 16;
    unsigned int grid_size = (unsigned int)((num_blocks + block_size - 1) / block_size);
    CUDA_CHECK(cudaEventRecord(kernel_start, 0));
    ctr_kernel<<<grid_size, block_size>>>(d_data, length, nonce_arg);
    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaEventRecord(kernel_stop, 0));

    // cudaMemcpy waits for the kernel to finish, so an error inside the
    // kernel is reported here.
    CUDA_CHECK(cudaMemcpy(out, d_data, length, cudaMemcpyDeviceToHost));

    CUDA_CHECK(cudaEventRecord(stop, 0));
    CUDA_CHECK(cudaEventSynchronize(stop));
    CUDA_CHECK(cudaEventElapsedTime(total_ms, start, stop));
    CUDA_CHECK(cudaEventElapsedTime(kernel_ms, kernel_start, kernel_stop));

    CUDA_CHECK(cudaEventDestroy(start));
    CUDA_CHECK(cudaEventDestroy(kernel_start));
    CUDA_CHECK(cudaEventDestroy(kernel_stop));
    CUDA_CHECK(cudaEventDestroy(stop));
}

void encrypt_gpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12])
{
    if (length == 0) {
        return;
    }

    // The command-line program encrypts one image, so it allocates the GPU
    // buffer for that call only. The times are not needed here.
    uint8_t *d_data = allocate_gpu_buffer(length);
    float total_ms = 0.0f;
    float kernel_ms = 0.0f;
    encrypt_gpu_timed(in, out, d_data, length, key, nonce, &total_ms, &kernel_ms);
    CUDA_CHECK(cudaFree(d_data));
}

void decrypt_gpu(const uint8_t *in, uint8_t *out, size_t length,
                 const uint8_t key[16], const uint8_t nonce[12])
{
    encrypt_gpu(in, out, length, key, nonce);
}
