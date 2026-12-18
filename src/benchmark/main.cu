// compare: times encrypt_cpu against encrypt_gpu on the same images and
// prints the times and the speedup.
//
//   compare                      three synthetic images: small, medium, large
//   compare <a.ppm> <b.ppm> ...  the same three, plus each PPM/PGM file given
//
// The report is printed in the terminal and saved in results/.

#include "encrypt_cpu.hpp"
#include "encrypt_gpu.hpp"
#include "cuda_check.hpp"
#include "hex.hpp"
#include "image.hpp"

#include <algorithm>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

// Timed runs per image, after one untimed warm-up run.
static const int num_repeats = 10;

// Same key and nonce as the README examples.
static const char *key_hex = "2b7e151628aed2a6abf7158809cf4f3c";
static const char *nonce_hex = "000102030405060708090a0b";

// The report goes to the terminal and, when it could be opened, to this file.
static FILE *log_file = nullptr;

struct TestImage {
    std::string name;
    Image image;
};

// Median, fastest, and slowest of the timed runs, in milliseconds.
struct Timing {
    double median = 0.0;
    double min = 0.0;
    double max = 0.0;
};

struct Result {
    std::string name;
    int width = 0;
    int height = 0;
    int channels = 0;
    size_t bytes = 0;
    Timing cpu;
    Timing gpu_total;
    Timing gpu_kernel;
    bool passed = false;
};

// printf to the terminal and to the log file.
static void report(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vprintf(format, args);
    va_end(args);

    if (log_file != nullptr) {
        va_start(args, format);
        vfprintf(log_file, format, args);
        va_end(args);
    }
}

static Timing summarize(std::vector<double> times)
{
    std::sort(times.begin(), times.end());
    Timing t;
    size_t n = times.size();
    t.median = n % 2 == 1 ? times[n / 2] : (times[n / 2 - 1] + times[n / 2]) / 2.0;
    t.min = times.front();
    t.max = times.back();
    return t;
}

// A color image filled with a fixed pattern. AES takes the same time on
// any bytes, so the content does not affect the timing.
static TestImage make_synthetic(const std::string &name, int width, int height)
{
    TestImage test;
    test.name = name;
    test.image.width = width;
    test.image.height = height;
    test.image.channels = 3;
    test.image.pixels.resize((size_t)width * height * 3);
    for (size_t i = 0; i < test.image.pixels.size(); i++) {
        test.image.pixels[i] = (uint8_t)(i * 7 + 3);
    }
    return test;
}

// Times one image on both sides and checks the GPU bytes against the CPU bytes.
static Result time_image(const TestImage &test, const uint8_t key[16], const uint8_t nonce[12])
{
    const std::vector<uint8_t> &original = test.image.pixels;
    size_t length = original.size();
    std::vector<uint8_t> cpu_out(length), gpu_out(length), gpu_back(length);

    Result result;
    result.name = test.name;
    result.width = test.image.width;
    result.height = test.image.height;
    result.channels = test.image.channels;
    result.bytes = length;

    // CPU: only the cipher is inside the clock. The image is already in memory.
    encrypt_cpu(original.data(), cpu_out.data(), length, key, nonce);
    std::vector<double> cpu_times;
    for (int r = 0; r < num_repeats; r++) {
        auto start = std::chrono::steady_clock::now();
        encrypt_cpu(original.data(), cpu_out.data(), length, key, nonce);
        auto stop = std::chrono::steady_clock::now();
        cpu_times.push_back(std::chrono::duration<double, std::milli>(stop - start).count());
    }
    result.cpu = summarize(cpu_times);

    // GPU: the buffer is allocated once, outside the timed runs, because
    // cudaMalloc is slow and is not part of the cipher.
    uint8_t *d_data = allocate_gpu_buffer(length);
    float total_ms = 0.0f;
    float kernel_ms = 0.0f;

    // The warm-up run pays for loading the kernel onto the GPU. It is not counted.
    encrypt_gpu_timed(original.data(), gpu_out.data(), d_data, length, key, nonce,
                      &total_ms, &kernel_ms);

    bool passed = true;
    std::vector<double> total_times, kernel_times;
    for (int r = 0; r < num_repeats; r++) {
        encrypt_gpu_timed(original.data(), gpu_out.data(), d_data, length, key, nonce,
                          &total_ms, &kernel_ms);
        total_times.push_back(total_ms);
        kernel_times.push_back(kernel_ms);
        // Every timed run must give exactly the CPU's bytes.
        passed = passed && gpu_out == cpu_out;
    }
    result.gpu_total = summarize(total_times);
    result.gpu_kernel = summarize(kernel_times);

    // Decrypting the GPU output on the GPU must give the original image back.
    encrypt_gpu_timed(gpu_out.data(), gpu_back.data(), d_data, length, key, nonce,
                      &total_ms, &kernel_ms);
    passed = passed && gpu_back == original;

    CUDA_CHECK(cudaFree(d_data));
    result.passed = passed;
    return result;
}

static void print_timing(const char *label, const Timing &t)
{
    report("  %-17s %10.3f ms   (min %.3f, max %.3f)\n", label, t.median, t.min, t.max);
}

static void print_result(const Result &r)
{
    print_timing("CPU", r.cpu);
    print_timing("GPU end-to-end", r.gpu_total);
    print_timing("GPU kernel only", r.gpu_kernel);
    if (r.passed) {
        report("  %-17s PASS (GPU bytes = CPU bytes, GPU decrypt gives the original)\n", "check");
        report("  %-17s %10.1fx\n\n", "speedup", r.cpu.median / r.gpu_total.median);
    } else {
        report("  %-17s FAIL (GPU output differs from the CPU), times not valid\n", "check");
        report("  %-17s %10s\n\n", "speedup", "n/a");
    }
}

static void print_summary(const std::vector<Result> &results)
{
    report("Summary (medians; speedup = CPU / GPU end-to-end)\n");
    report("%-22s %-16s %12s %12s %12s %12s %9s\n",
           "image", "size", "bytes", "CPU ms", "GPU e2e ms", "kernel ms", "speedup");
    for (const Result &r : results) {
        std::string size = std::to_string(r.width) + "x" + std::to_string(r.height) +
                           "x" + std::to_string(r.channels);
        char speedup[32];
        if (r.passed) {
            snprintf(speedup, sizeof(speedup), "%.1fx", r.cpu.median / r.gpu_total.median);
        } else {
            snprintf(speedup, sizeof(speedup), "FAIL");
        }
        report("%-22s %-16s %12zu %12.3f %12.3f %12.3f %9s\n",
               r.name.c_str(), size.c_str(), r.bytes,
               r.cpu.median, r.gpu_total.median, r.gpu_kernel.median, speedup);
    }
}

// Opens results/timings-YYYYMMDD-HHMMSS.txt. The time is in the name so a
// second run on the same day does not overwrite a log the report cites.
static void open_log(const std::tm &now)
{
    std::error_code ec;
    std::filesystem::create_directories("results", ec);

    char path[64];
    strftime(path, sizeof(path), "results/timings-%Y%m%d-%H%M%S.txt", &now);
    log_file = fopen(path, "w");
    if (log_file == nullptr) {
        fprintf(stderr, "warning: cannot create %s, the report is only printed\n", path);
    } else {
        printf("Saving the report to %s\n\n", path);
    }
}

static void print_header(const cudaDeviceProp &prop, const std::tm &now)
{
    int runtime_version = 0;
    int driver_version = 0;
    CUDA_CHECK(cudaRuntimeGetVersion(&runtime_version));
    CUDA_CHECK(cudaDriverGetVersion(&driver_version));

    char date[32];
    strftime(date, sizeof(date), "%Y-%m-%d %H:%M:%S", &now);

    report("CPU vs GPU timing: AES-128 counter mode, encrypt (%s)\n", date);
    report("GPU: %s, compute capability %d.%d, L2 cache %.1f MB\n",
           prop.name, prop.major, prop.minor, prop.l2CacheSize / (1024.0 * 1024.0));
    report("CUDA: built with nvcc %d.%d, runtime %d.%d, driver supports %d.%d\n",
           __CUDACC_VER_MAJOR__, __CUDACC_VER_MINOR__,
           runtime_version / 1000, (runtime_version % 1000) / 10,
           driver_version / 1000, (driver_version % 1000) / 10);
#ifdef NDEBUG
    report("Build: release (optimized)\n");
#else
    report("Build: debug, NOT optimized, do not use these times in the report\n");
#endif
    report("Baseline: encrypt_cpu, the naive sequential CPU version of the same cipher.\n");
    report("Each time is the median of %d runs after 1 untimed warm-up run.\n", num_repeats);
    report("CPU time is the cipher only; images are already in memory.\n");
    report("GPU end-to-end = key schedule + copy to GPU + kernel + copy back.\n");
    report("GPU kernel only is shown for reference and is not used for the speedup.\n\n");
}

int main(int argc, char **argv)
{
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            printf("usage: compare [image.ppm ...]\n");
            printf("Times the CPU and the GPU on three synthetic images and on any PPM/PGM files given.\n");
            return 1;
        }
    }

    uint8_t key[16], nonce[12];
    parse_hex(key_hex, key, 16);
    parse_hex(nonce_hex, nonce, 12);

    // Load every file before any timing, so a bad path stops the run early.
    std::vector<TestImage> files;
    for (int i = 1; i < argc; i++) {
        TestImage test;
        test.name = argv[i];
        std::string error;
        if (!load_ppm(argv[i], test.image, error)) {
            fprintf(stderr, "error: %s\n", error.c_str());
            return 1;
        }
        files.push_back(test);
    }

    setup_gpu();
    cudaDeviceProp prop;
    CUDA_CHECK(cudaGetDeviceProperties(&prop, 0));

    // The large image is at least 4096 x 4096 x 3 bytes (48 MB) and at least
    // twice the L2 cache, so its time is not just reads from the cache.
    int large_side = 4096;
    while ((double)large_side * large_side * 3 < 2.0 * prop.l2CacheSize) {
        large_side += 1024;
    }

    std::vector<TestImage> tests;
    tests.push_back(make_synthetic("small (synthetic)", 512, 512));
    tests.push_back(make_synthetic("medium (synthetic)", 1920, 1080));
    tests.push_back(make_synthetic("large (synthetic)", large_side, large_side));
    for (const TestImage &f : files) {
        tests.push_back(f);
    }

    std::time_t seconds = std::time(nullptr);
    std::tm now;
#ifdef _WIN32
    localtime_s(&now, &seconds);
#else
    localtime_r(&seconds, &now);
#endif
    open_log(now);
    print_header(prop, now);

    std::vector<Result> results;
    bool all_passed = true;
    for (const TestImage &test : tests) {
        report("%s: %d x %d, %d channel%s, %zu bytes\n", test.name.c_str(),
               test.image.width, test.image.height, test.image.channels,
               test.image.channels == 1 ? "" : "s", test.image.pixels.size());
        fflush(stdout);

        Result r = time_image(test, key, nonce);
        print_result(r);
        results.push_back(r);
        all_passed = all_passed && r.passed;
    }

    print_summary(results);

    if (log_file != nullptr) {
        fclose(log_file);
    }
    return all_passed ? 0 : 1;
}
