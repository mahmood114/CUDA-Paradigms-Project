# Timer medians

`build\compare.exe` was run 10 times. Each run already reports the median of its own 10 timed encrypts, after one discarded warm-up. The numbers below are the median of those 10 reported medians.

GPU: NVIDIA GeForce RTX 3080 Laptop GPU, compute capability 8.6, L2 cache 4.0 MB
CUDA: built with nvcc 13.4, runtime 13.5, driver supports 13.5
Build: release (optimized)

Times are milliseconds. Speedup is the CPU median divided by the GPU end-to-end median.

| Image | Size | CPU ms | GPU end-to-end ms | GPU kernel ms | Speedup |
|---|---|---:|---:|---:|---:|
| small (synthetic) | 512x512x3 | 12.133 | 0.959 | 0.271 | 12.7x |
| medium (synthetic) | 1920x1080x3 | 93.606 | 8.125 | 1.981 | 11.5x |
| large (synthetic) | 4096x4096x3 | 751.320 | 66.893 | 24.522 | 11.2x |
