# Benchmark notes

AES-128 in counter mode, encrypt only. Decrypt is the same operation. The CPU and the GPU run the same cipher on the same bytes. Every run below matched the CPU output byte for byte, and decrypting the GPU output gave the original image back.

## How a number is taken

`compare` (`build\compare.exe`), Release build, nvcc 13.4.

- CPU time is `encrypt_cpu` only. The image is already in memory. File load and save are outside the clock.
- GPU end-to-end is the key schedule, the copy to the GPU, the kernel, and the copy back, measured with CUDA events. The GPU buffer is allocated once, before the clock.
- GPU kernel-only is the kernel by itself. It is listed so the copy cost is visible. Speedup is CPU time divided by GPU end-to-end time.
- One warm-up encrypt is run and thrown away. The published time is the median of the next 10. The min and max of those 10 are in the log files.
- Baseline: `encrypt_cpu`, the naive sequential CPU version. One block after another, not one GPU thread.

Machine: NVIDIA GeForce RTX 3080 Laptop GPU, compute capability 8.6, L2 cache 4.0 MB. CUDA runtime 13.5. The driver supports CUDA 13.5.

Images, all color, filled with a fixed byte pattern (AES takes the same time on any bytes):

| Name | Size | Bytes | Against the 4 MB L2 cache |
|---|---|---:|---|
| small | 512×512 | 0.75 MB | fits in L2 |
| medium | 1920×1080 | 5.9 MB | larger than L2 |
| large | 4096×4096 | 48 MB | about 12× L2 |

`data\sample.ppm` is 150×100, 45,000 bytes. It was included in the first log only.

## Four runs of compare

Same command, `build\compare.exe`, a few minutes apart on 18 Dec 2026. Times are milliseconds, medians of 10.

| Log | Small CPU / GPU / speedup | Medium CPU / GPU / speedup | Large CPU / GPU / speedup |
|---|---|---|---|
| `results/timings-20261218-135847.txt` | 12.91 / 0.764 / 16.9× | 105.2 / 4.288 / 24.5× | 786.1 / 29.04 / 27.1× |
| `results/timings-20261218-140954.txt` | 11.54 / 0.714 / 16.2× | 91.52 / 4.185 / 21.9× | 733.6 / 26.51 / 27.7× |
| `results/timings-20261218-141050.txt` | 12.48 / 0.725 / 17.2× | 92.65 / 4.353 / 21.3× | 753.4 / 29.95 / 25.2× |
| `results/timings-20261218-141129.txt` | 12.65 / 0.742 / 17.1× | 110.9 / 4.302 / 25.8× | 743.1 / 27.19 / 27.3× |

The latest log, 14:11:29, also has the spread of its 10 runs:

| Image | CPU min–max | GPU end-to-end min–max | GPU kernel median |
|---|---|---|---|
| small | 11.89–16.75 ms | 0.732–0.787 ms | 0.266 ms |
| medium | 98.7–126.5 ms | 4.164–4.527 ms | 1.753 ms |
| large | 724–858 ms | 26.12–29.88 ms | 10.07 ms |

The first log also timed `sample.ppm`: CPU 0.669 ms, GPU end-to-end 0.112 ms, kernel 0.050 ms, speedup 6.0×.

What this says: the GPU is faster on every size, and the speedup grows as the image grows, from about 16× to about 27×. The kernel is about a third of the GPU end-to-end time (10 ms of 27 ms on the large image), so most of the GPU time is moving the bytes, not the AES rounds. The four runs agree on the GPU times. The CPU time moves more (the medium image goes from 92 ms to 111 ms), and that is what moves the speedup between 21× and 26× on that image.

## Warm-up run

Separate program, same cipher and same three sizes, plus `sample.ppm` at the end. It records the warm-up instead of discarding it, then takes the median of the 10 runs after it. This was one run, not one of the four logs above, so its absolute times are not the table above. The ratio is the point: warm-up divided by the median. Above 1 means the warm-up was slower.

| Image | CPU warm-up / median | GPU end-to-end warm-up / median | GPU kernel warm-up / median |
|---|---|---|---|
| 512×512 | 11.13 / 11.46 ms (0.97) | 0.797 / 0.718 ms (1.11) | 0.267 / 0.266 ms (1.00) |
| 1920×1080 | 90.5 / 92.2 ms (0.98) | 5.02 / 5.06 ms (0.99) | 1.74 / 1.75 ms (1.00) |
| 4096×4096 | 763 / 735 ms (1.04) | 36.8 / 39.0 ms (0.94) | 13.6 / 11.9 ms (1.14) |
| sample.ppm | 0.785 / 0.687 ms (1.14) | 0.301 / 0.148 ms (2.04) | 0.117 / 0.055 ms (2.13) |

On the three sizes used for the speedup, the warm-up is inside the normal spread of the 10 runs. Dropping it does not change those medians. The sample image, run last, is the exception: its first GPU call took about twice the later ones, which is 0.15 ms. An extra fraction of a millisecond only shows up when the whole encrypt is that short.

The warm-up is still kept. The first call is where the CPU brings the code into cache and the GPU loads the kernel and raises its clocks. On a quiet machine that cost was small. On a cold start it would land on the first of the 10 runs and pull the minimum down.
