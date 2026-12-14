# Literature survey: image encryption, 2020–2026

Survey date: 14 December 2026.

This note uses the same rules as `report/literature-survey.md`, with the date window opened from 1 January 2020 through 14 December 2026. The project is unchanged: one image cipher, a sequential CPU implementation, and the same cipher on an NVIDIA GPU with CUDA. The cipher is not chosen yet.

The shorter note already reads the papers whose first publication date is on or after 14 December 2024. This note does not repeat that reading. It covers what the longer window adds, and the last section points back to the papers that sit in both notes.

## How the search was limited

Two filters were applied together.

- First public date on or after 1 January 2020, and no later than 14 December 2026. The date used is the earlier of the journal issue date and the Crossref created date. A paper whose journal issue is dated 2020, but which was first posted in 2019, was left out.
- At least 50 citations in Crossref’s `is-referenced-by-count` field, retrieved on 14 December 2026. Crossref counts citations from Crossref-indexed publications. Google Scholar counts are often higher. A paper under 50 in Crossref was not treated as qualified.

The search was run in Crossref, sorted by citation count, with queries for image encryption, chaotic image encryption, parallel image encryption, and CUDA or GPU encryption. Abstracts were read from publisher records and from one open review, Zhang and Liu (2023). IEEE and Elsevier papers are paywalled. Their methods are reported from abstracts, or, for Song et al. (2023), from the description in that review. No equation is reproduced here.

Crossref’s title search for “image encryption” is noisy: the most-cited hits are papers about image synthesis and segmentation, because the word “image” dominates. Those were dropped. The table below is the top of the list that is actually about encryption, not every chaos-map paper that clears 50 citations. There are hundreds of those.

## The result that matters for this project

Opening the window back to 2020 does not produce a CUDA image-encryption paper with 50 Crossref citations.

The papers that clear both filters are still chaos-based image ciphers. From 2020 to 2023 they already use the same two steps that the 2025 papers use: permute pixel positions, then diffuse pixel values with a chaotic keystream. The 2025 papers add new maps. They do not change the shape.

The parallel design that does clear 50 citations is Song et al. (2023), with 110 Crossref citations. Zhang and Liu (2023) describe it as four threads. Each thread scrambles two bit-planes, and further threads build the keystream during diffusion. That is a CPU thread split, not a CUDA kernel.

The highest-cited CUDA image-encryption paper found in the window remains Kıran (2024), at 25 Crossref citations. The highest-cited GPU implementations of AES in the window are also under 50: Tezcan (2021) at 43, and Lee et al. (2022) at 31. They are recorded at the end. They do not enter the table.

## Papers that met both filters

Citation counts are Crossref counts on 14 December 2026. “Read” means an abstract or a review section was read. “Title only” means the bibliographic record was checked and the method was not.

| Paper | Venue and date | Citations | What it contributes here |
| --- | --- | --- | --- |
| Xian and Wang (2021) | *Information Sciences*, 547, 1154–1169. First posted 7 October 2020 | 416 | Fractal sorting matrix for scrambling, then global diffusion with two chaotic sequences. Read |
| Zhang and Liu (2023) | *Mathematics*, 11(11), 2585. Published 5 June 2023 | 360 | Review of the permutation–diffusion structure and of the tests used to judge it. Read |
| Gao, Mou, et al. (2022) | *Nonlinear Dynamics*, 108(1), 613–636. 12 January 2022 | 311 | Several images fused, then one channel scrambled and diffused. Read |
| Hua, Zhu, Yi, Zhang, and Huang (2021) | *Information Sciences*, 546, 1063–1083. First posted 30 September 2020 | 310 | All three colour planes permuted together. Diffusion follows a secret order. Read |
| Wang and Gao (2020) | *Information Sciences*, 539, 195–214. First posted 20 June 2020 | 305 | Boolean-network key and a matrix product. Title only |
| Lin, Wang, Cui, et al. (2022) | *IEEE Transactions on Industrial Informatics*, 18(12), 8839–8850. December 2022 | 303 | A hyperchaotic system applied to biomedical images. Title only |
| Kong, Yu, Yao, et al. (2024) | *Neural Networks*, 171, 85–103. March 2024 | 299 | A memristive neural network, an FPGA implementation, and an image-encryption application. Title only |
| Lai, Wan, Zhang, and Chen (2023) | *IEEE Transactions on Neural Networks and Learning Systems*, 34(10), 7824–7837. October 2023 | 297 | A memristive Hopfield network applied to image encryption. Title only |
| Mansouri and Wang (2020) | *Information Sciences*, 520, 46–62. May 2020 | 293 | A one-dimensional chaotic map, then an image cipher. Title only |
| Hua, Zhu, Chen, and Li (2021) | *Nonlinear Dynamics*, 104(4), 4505–4522. 2 May 2021 | 291 | Orthogonal Latin squares and a two-dimensional chaotic system. Title only |
| DeepEDN: Ding et al. (2021) | *IEEE Internet of Things Journal*, 8(3), 1504–1518. First posted 28 July 2020 | 277 | A neural network learns the encryption. Not a key-based cipher. Read |
| Song, Fu, Zheng, Tie, Liu, and Chen (2023) | *Mathematics and Computers in Simulation*, 204, 71–88. Issue dated February 2023 | 110 | Bit-planes encrypted on separate threads. The parallel paper in this window. Read via Zhang and Liu (2023) |

The nine papers from 14 December 2024 onward are listed in `report/literature-survey.md`. The highest of them is Gao, Iu, et al. (2025), at 281 Crossref citations. They belong in this window. Their reading is in that note.

## What these papers mean by image encryption

Zhang and Liu (2023) state the structure used by most chaotic image ciphers in the spatial domain, which means the cipher operates on pixel values rather than on a transform of the image. It has two phases.

In permutation, pixel positions change and pixel values stay the same. The aim is to break the similarity between neighbouring pixels. In diffusion, pixel values are modified in order, so that a small change in one pixel changes almost the whole ciphertext. They treat sensitivity to the initial state, and the pseudo-random sequence a chaotic map produces, as the reason a chaotic map is used to build that order and that keystream.

Xian and Wang (2021), the most-cited paper in this table, is that structure with a particular permutation. They define a fractal sorting matrix: a square matrix that contains each integer from 1 to \(N^2\) once, with a self-similar order that can be built by iteration. Scrambling follows that order instead of a row-by-row scan. Diffusion is then global, using two chaotic sequences. They report a faster encryption than the methods they compare, a higher pass rate on local Shannon entropy, and ciphertext that survives cropping and noise better. The implementation they name is MATLAB.

Hua et al. (2021) encrypt the three colour planes together. Cross-plane permutation shuffles row and column positions inside all three planes in one step. Diffusion is non-sequential: pixels are processed in a secret order rather than in raster order. The keystream comes from a two-dimensional logistic-tent-modular map, which they introduce because they want a wide chaotic range and trajectories that fill the plane more evenly than the maps they compare. “Non-sequential” here is still an order. Pixel \(k\) in that order can depend on pixel \(k-1\). It is not a set of independent pixels.

Gao, Mou, et al. (2022) encrypt several images as one set. The key depends on the pixel values of the set. The images are fused, converted from RGB to HSV, and then one HSV channel is scrambled and diffused. Scrambling uses an index sequence from the chaotic system. Diffusion uses splitting, stacking, and chaotic matrices. They report both speed and the usual security checks. The dependence of the key on the plaintext means the receiver needs that key, or an agreed way to rebuild it, before decryption. That is a design choice to record if this shape is ever implemented. It is not required for a CUDA mapping.

Ding et al. (2021) are the exception in the table. DeepEDN does not apply a key and an inverse formula. A CycleGAN maps a medical image into another image domain, which they treat as the ciphertext, and a reconstruction network maps it back. A third network tries to find a region of interest in the ciphertext. They evaluate it on chest X-rays. Decryption is a learned reconstruction, so exact byte-for-byte reversal of a formula is not what the paper claims. A CPU-versus-CUDA study of one cipher has nothing to implement twice in this design.

## Where the work can run in parallel

Zhang and Liu (2023) are explicit that the diffusion phase is sequential: values are modified so that one pixel change spreads across the image. That sentence is the constraint on a GPU. A kernel that assigns one thread per pixel cannot implement a diffusion in which each pixel reads the previous ciphertext pixel.

The parallel work they review stays small. Song et al. (2023) use four threads for bit-level encryption. Each thread scrambles two bit-planes, and other threads generate the keystream so that diffusion spends less time waiting for the keystream. Four threads occupy a CPU. They do not occupy a GPU, and they do not remove the ordered diffusion. They only share it.

Hua et al. (2021) do the three colour planes in one permutation. That is concurrent work across planes, which maps to threads, and then an ordered diffusion, which does not. Gao, Mou, et al. (2022) reduce the encryption to one channel of a fused image. That makes the cipher faster by doing less, not by running the same work on many threads.

Nothing in the qualifying set reports a CUDA launch, a GPU name, or a comparison of end-to-end GPU time against a sequential CPU baseline of the same cipher.

## How these papers decide that a cipher worked

Zhang and Liu (2023) collect the checks the field uses: key space, histograms, correlation of adjacent pixels, entropy, and differential tests. They define NPCR as the measure of how many pixels change when the plaintext changes. UACI, used alongside it in the papers they review, measures the average size of those changes. Xian and Wang (2021) add local Shannon entropy, cropping, and noise. A cropped or noisy ciphertext should still decrypt to a recognisable image if the claim is robustness. That is a different claim from “decryption of a clean ciphertext returns every original byte.”

The same warning as in the shorter note applies here. These checks ask whether the ciphertext looks random and whether a one-pixel plaintext change spreads. They do not prove that the CUDA kernel matches the CPU. Xian and Wang (2021) time their MATLAB implementation against other ciphers. That is not a GPU-versus-CPU speedup, and it is not a median of repeated runs on a named device.

## What to take into the project

The longer window makes the cipher choice narrower, not wider.

The cited literature from 2020 through 2023 already fixed the shape: a chaotic keystream, a permutation, and a diffusion that walks pixels in some order. The 2025 papers keep that shape and replace the map. Implementing a new memristive map, which is what Kong et al. (2024), Lai et al. (2023), and Gao, Iu, et al. (2025) are cited for, does not answer the course question. DeepEDN does not either. It replaces the cipher with a trained network.

For a CUDA comparison, two facts from this window matter.

Permutation of independent pixels, or of independent blocks, can be one thread per pixel. Xian and Wang’s sorting matrix is a permutation of that kind: each pixel is sent to a new index. Diffusion as Zhang and Liu define it cannot. Song et al. (2023) show the split people actually publish when they want speed: a handful of threads, one per bit-plane, with the keystream built alongside. A GPU version of that idea is one thread per pixel for the permutation and for any XOR that does not read a neighbour, and a block-sized chain only where diffusion must stay ordered.

The GPU papers that missed the citation bar say the same thing in cipher language. Lee et al. (2022) speed up AES in counter mode and in ECB mode, on V100, T4, and RTX 3080 GPUs. Both modes encrypt a block without reading the previous ciphertext block. Cipher-block chaining does not. If the course cipher is a block cipher, counter mode is the mode that matches one thread per block. If the course cipher is a chaotic permutation-diffusion cipher, the permutation and the keystream XOR are the part that matches that mapping, and the ordered diffusion is the part that stays inside a block or stays on the CPU.

The first program is still the sequential cipher, checked by decrypting back to the original bytes. The CUDA program uses the same steps. The papers in this table are the description of those steps. They are not a timing protocol.

## Papers that were close and were left out

First posted before 1 January 2020, even though the journal issue is dated 2020:

- Wang and Gao, “Image encryption algorithm for synchronously updating Boolean networks based on matrix semi-tensor product theory,” *Information Sciences*, 507, 16–36. Issue dated January 2020. Crossref created date 16 August 2019. Crossref citations: 370.

Inside the date window, but under 50 Crossref citations:

- Tezcan (2021), “Optimization of Advanced Encryption Standard on graphics processing units,” *IEEE Access*, 9, 67315–67326. Crossref citations: 43. AES on a GPU. Not an image cipher.
- Lee, Seo, Seo, and Hwang (2022), “Efficient implementation of AES-CTR and AES-ECB on GPUs with applications for high-speed FrodoKEM and exhaustive key search,” *IEEE Transactions on Circuits and Systems II*, 69(6), 2962–2966. Crossref citations: 31. Counter mode and ECB are the parallel modes. The applications are a post-quantum key exchange and a key search, not images. They report throughput on V100, T4, and RTX 3080.
- Kıran (2024), “A novel chaos-based encryption technique with parallel processing using CUDA for mobile powerful GPU control center.” Crossref citations: 25. Logistic-map XOR of image channels on a GPU. This is the highest-cited CUDA image-encryption paper the search returned.
- Ulutas (2025), a memristor and DNA cipher on a Jetson TX2. Crossref citations: 23. Recorded in the shorter note.
- Bezerra, Molter, Machado, Soares, and de Almeida Camargo (2024), “A novel single kernel parallel image encryption scheme based on a chaotic map,” *Journal of Real-Time Image Processing*, 21(4). Crossref citations: 13. One CUDA kernel for a chaotic image cipher.

## References

Bezerra, J. I. M., Molter, A., Machado, G., Soares, R. I., & de Almeida Camargo, V. V. (2024). A novel single kernel parallel image encryption scheme based on a chaotic map. *Journal of Real-Time Image Processing, 21*(4). https://doi.org/10.1007/s11554-024-01506-9

Ding, Y., Wu, G., Chen, D., Zhang, N., Gong, L., Cao, M., & Qin, Z. (2021). DeepEDN: A deep-learning-based image encryption and decryption network for Internet of Medical Things. *IEEE Internet of Things Journal, 8*(3), 1504–1518. https://doi.org/10.1109/JIOT.2020.3012452

Gao, S., Iu, H. H.-C., Erkan, U., Simsek, C., Toktas, A., Cao, Y., Wu, R., Mou, J., Li, Q., & Wang, C. (2025). A 3D memristive cubic map with dual discrete memristors: Design, implementation, and application in image encryption. *IEEE Transactions on Circuits and Systems for Video Technology, 35*(8), 7706–7718. https://doi.org/10.1109/TCSVT.2025.3545868

Gao, X., Mou, J., Xiong, L., Sha, Y., Yan, H., & Cao, Y. (2022). A fast and efficient multiple images encryption based on single-channel encryption and chaotic system. *Nonlinear Dynamics, 108*(1), 613–636. https://doi.org/10.1007/s11071-021-07192-7

Hua, Z., Zhu, Z., Chen, Y., & Li, Y. (2021). Color image encryption using orthogonal Latin squares and a new 2D chaotic system. *Nonlinear Dynamics, 104*(4), 4505–4522. https://doi.org/10.1007/s11071-021-06472-6

Hua, Z., Zhu, Z., Yi, S., Zhang, Z., & Huang, H. (2021). Cross-plane colour image encryption using a two-dimensional logistic tent modular map. *Information Sciences, 546*, 1063–1083. https://doi.org/10.1016/j.ins.2020.09.032

Kıran, H. E. (2024). A novel chaos-based encryption technique with parallel processing using CUDA for mobile powerful GPU control center. *Chaos and Fractals*. https://doi.org/10.69882/adba.chf.2024072

Kong, X., Yu, F., Yao, W., Cai, S., Zhang, J., & Lin, H. (2024). Memristor-induced hyperchaos, multiscroll and extreme multistability in fractional-order HNN: Image encryption and FPGA implementation. *Neural Networks, 171*, 85–103. https://doi.org/10.1016/j.neunet.2023.12.008

Lai, Q., Wan, Z., Zhang, H., & Chen, G. (2023). Design and analysis of multiscroll memristive Hopfield neural network with adjustable memductance and application to image encryption. *IEEE Transactions on Neural Networks and Learning Systems, 34*(10), 7824–7837. https://doi.org/10.1109/TNNLS.2022.3146570

Lee, W.-K., Seo, H., Seo, S. C., & Hwang, S. O. (2022). Efficient implementation of AES-CTR and AES-ECB on GPUs with applications for high-speed FrodoKEM and exhaustive key search. *IEEE Transactions on Circuits and Systems II: Express Briefs, 69*(6), 2962–2966. https://doi.org/10.1109/TCSII.2022.3164089

Lin, H., Wang, C., Cui, L., Sun, Y., Xu, C., & Yu, F. (2022). Brain-like initial-boosted hyperchaos and application in biomedical image encryption. *IEEE Transactions on Industrial Informatics, 18*(12), 8839–8850. https://doi.org/10.1109/TII.2022.3155599

Mansouri, A., & Wang, X. (2020). A novel one-dimensional sine powered chaotic map and its application in a new image encryption scheme. *Information Sciences, 520*, 46–62. https://doi.org/10.1016/j.ins.2020.02.008

Song, W., Fu, C., Zheng, Y., Tie, M., Liu, J., & Chen, J. (2023). A parallel image encryption algorithm using intra bitplane scrambling. *Mathematics and Computers in Simulation, 204*, 71–88. https://doi.org/10.1016/j.matcom.2022.07.029

Tezcan, C. (2021). Optimization of Advanced Encryption Standard on graphics processing units. *IEEE Access, 9*, 67315–67326. https://doi.org/10.1109/ACCESS.2021.3077551

Ulutas, H. (2025). A novel memristor-based hyperchaotic hybrid encryption system with DNA for image encryption on the Jetson TX2. *Scientific Reports*. https://doi.org/10.1038/s41598-025-21604-3

Wang, X., & Gao, S. (2020a). Image encryption algorithm based on the matrix semi-tensor product with a compound secret key produced by a Boolean network. *Information Sciences, 539*, 195–214. https://doi.org/10.1016/j.ins.2020.06.030

Wang, X., & Gao, S. (2020b). Image encryption algorithm for synchronously updating Boolean networks based on matrix semi-tensor product theory. *Information Sciences, 507*, 16–36. https://doi.org/10.1016/j.ins.2019.08.041

Xian, Y., & Wang, X. (2021). Fractal sorting matrix and its application on chaotic image encryption. *Information Sciences, 547*, 1154–1169. https://doi.org/10.1016/j.ins.2020.09.055

Zhang, B., & Liu, L. (2023). Chaos-based image encryption: Review, application, and challenges. *Mathematics, 11*(11), 2585. https://doi.org/10.3390/math11112585
