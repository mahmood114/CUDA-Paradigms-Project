# Literature survey: image encryption for a CPU–CUDA comparison

Survey date: 14 December 2026.

This note is a reading record for the CS521 project. The algorithm is image encryption and decryption. The comparison is a sequential CPU implementation against the same cipher on an NVIDIA GPU with CUDA. The cipher itself is not chosen yet. The survey was limited to work that can inform that choice and the parallel mapping.

## How the search was limited

Two filters were applied together.

- Publication date on or after 14 December 2024, and no later than 14 December 2026. Where a journal issue is dated 2025 but the article was first posted earlier, the earlier date was used. Those articles were left out.
- At least 50 citations in Crossref’s `is-referenced-by-count` field, retrieved on 14 December 2026. Crossref counts citations from Crossref-indexed publications. Google Scholar counts are often higher. A paper that clears 50 in Crossref clears a count of 50. A paper under 50 in Crossref was not treated as qualified, because a second index was not used to push it over the line.

The search was run in Crossref, sorted by citation count, with title and bibliographic queries for image encryption, parallel image encryption, surveys of that topic, and GPU or CUDA encryption. Abstracts were read from publisher records, university repository records, and Crossref. The IEEE and Elsevier papers below are paywalled. Their methods are reported from the abstracts, not from the full PDFs. No equation from those papers is reproduced here.

## The result that matters for this project

No image-encryption paper in this two-year window that actually runs on CUDA, or on an NVIDIA GPU, has 50 Crossref citations.

The papers that clear both filters are chaos-based image ciphers, published mostly in IEEE transactions and in Elsevier journals. A few of them split the image into color channels or blocks and encrypt those pieces at the same time. That split is the part this project can use. The new chaotic map in each paper is there so the authors can claim a new cipher. It is not required in order to put image encryption on a GPU.

The closest GPU paper found inside the date window is Ulutas (2025), a memristor and DNA cipher run on an NVIDIA Jetson TX2. Crossref lists 23 citations. It does not enter the survey. A 2025 survey of symmetric ciphers on GPUs (the *Journal of Intelligent Informatics Networking and Cybersecurity* article of 10 May 2025) has 1 Crossref citation. It does not enter either.

## Papers that met both filters

Citation counts are Crossref counts on 14 December 2026.

| Paper | Venue and date | Citations | What it contributes here |
| --- | --- | --- | --- |
| Gao, Iu, et al. (2025a) | *IEEE TCSVT*, 35(8), 7706–7718. Published 26 February 2025 | 281 | A new chaotic map, then permutation and diffusion on an image |
| Yu, He, Yao, Cai, and Xu (2025) | *IEEE TCAD*. Issue dated December 2025 | 149 | A memristive neural network, a hardware implementation, and an image-encryption application. Read from the title and bibliographic record only |
| Gao, Zhang, et al. (2025) | *IEEE Internet of Things Journal*, 12(11), 18115–18124. Online 10 February 2025 | 184 | Channels and blocks encrypted at the same time. The most useful parallel design in this set |
| Gao, Wu, et al. (2025) | *Computer Science Review*, 58, 100816. November 2025 | 135 | Review of chaos-based video encryption and of the tests used to judge it |
| Alexan, Youssef, et al. (2025) | *Scientific Reports*. 21 March 2025 | 98 | Several images encrypted together. One stage is a block cipher in counter mode |
| Alexan, Hosny, and Gabr (2025) | *Cluster Computing*. Online 28 April 2025 | 84 | An image cube, XOR keystreams, and S-boxes, with parallel processing |
| Alexan, El Shabasy, Ehab, and Maher (2025) | *Scientific Reports*. 25 August 2025 | 80 | Chaotic keystream, substitution, scrambling, and a geometric permutation |
| Liu, Song, Zheng, Fu, Chen, and Wang (2025) | *Expert Systems with Applications*, 279, 127404. 15 June 2025 | 79 | Only a selected region is encrypted. The three color channels of a pixel are encrypted in parallel |
| Lai and Liu (2025) | *Science China Technological Sciences*, 68(3). 14 February 2025 | 73 | A family of schemes from a hyperchaotic system and cellular-automaton neighborhoods. Read from the title and bibliographic record only |

## What these papers mean by image encryption

An image is a grid of bytes. Neighboring bytes are similar, so a cipher written for text leaves patterns in a picture unless it also moves pixels around. The recent highly cited papers answer that in two steps, which they call confusion and diffusion.

Confusion rearranges pixels, or bits inside pixels, so that a region of the picture is no longer a region of the ciphertext. Diffusion changes pixel values so that a small change in the plaintext spreads across the ciphertext. Gao, Iu, et al. (2025a) generate the keystream from a three-dimensional memristive cubic map with two discrete memristors, then apply a quaternary permutation and a diffusion step they call dynamic emanating diffusion. They judge the result by whether confusion and diffusion are both strong enough to resist cryptanalysis.

Alexan, El Shabasy, et al. (2025) say directly why a standard text cipher is an awkward fit. AES and DES handle text, but an image is redundant and the authors want the encryption to finish fast enough for real-time use. Their scheme still uses the same two ideas: a substitution box changes byte values, Langton’s ant scrambles pixels, and Arnold’s cat map applies a further geometric permutation. The keystream comes from a five-dimensional hyperchaotic system.

Gao, Wu, et al. (2025) review the same idea for video, which is a sequence of images. They treat sensitivity to the initial state of the chaotic system as the reason chaos is used to build keys. A tiny change in the key or in the starting state is supposed to produce a different ciphertext. They also say that ordinary ciphers are under pressure on video because of attack resistance and the randomness of the key. The review classifies chaotic systems and the metrics used to compare them. Those metrics are the ones listed in the next section.

## Where the work can run in parallel

Three papers in the qualifying set describe a parallel split. None of them reports a CUDA kernel.

Gao, Zhang, et al. (2025) separate the red, green, and blue channels, mix information across the channels, and then encrypt the three resulting channels at the same time. Inside each channel they encrypt blocks at the same time. They introduce the split so that the blocks share the work evenly. The keystream comes from a two-dimensional logistic–Rulkov neuron map, which they use because a single logistic map does not give them enough independent key material. They report that the parallel form cuts computation time by about 83.3 percent relative to their own non-parallel version of the scheme. They do not report a GPU model, a CUDA runtime, or a comparison against a one-thread CPU baseline of a standard cipher. The 83.3 percent figure is a reduction against their sequential variant, not a speedup of a GPU over a CPU.

Alexan, Hosny, and Gabr (2025) stack several color images into a cube and process that cube with parallel processing. Keys come from a four-dimensional Chen system and from the Mersenne Twister. Six substitution boxes, also built from the Chen system, are applied on the color channels and along each axis of the cube. The value step is an XOR with the keystream. They report an encryption rate of 96.4 megabits per second and a key space of \(2^{4624}\). Again, the paper does not identify a GPU.

Liu et al. (2025) do not encrypt the whole image. A lightweight salient-object detector marks a region of interest, the region is cropped to its boundary, and only that region is encrypted. Within the encryption, the three color channels of each pixel are handled in parallel. Side information about the region is hidden in the image with reversible steganography so it does not travel as a separate file. The detector is a neural network. That is a different project from a cipher comparison. The useful piece is the small one: once a pixel is independent of the pixel before it, its channels can be encrypted together.

Alexan, Youssef, et al. (2025) is the paper in this set that uses a conventional block cipher. Several satellite images are merged into one image. Each color channel then goes through four stages: an additive mix with a memristor-hyperchaotic key after a singular-value decomposition, RC5 in counter mode combined with XOR, a Hill cipher driven by a six-dimensional hyperchaotic key, and a substitution box built from a modified Blum–Blum–Shub generator. Counter mode matters for CUDA. In counter mode the block index determines the keystream, so block \(i\) does not need the ciphertext of block \(i-1\). The other three stages in that paper are not, by themselves, a CUDA design.

The diffusion steps in the other papers are the part that resists a one-thread-per-pixel mapping. Wang-style cross-coupled diffusion and Gao’s “emanating” diffusion spread a change from one pixel into others in a defined order. A chain of that kind is serial along the chain. Gao, Zhang, et al. (2025) avoid putting the whole image on one chain by encrypting blocks separately. That is the pattern that matches a GPU: one thread per pixel, or one thread per block, only where the cipher does not require the previous pixel.

## How these papers decide that a cipher worked

The qualifying papers do not stop at “the picture looks like noise.” They publish a repeated set of checks. Alexan, Hosny, and Gabr (2025) give a full numerical example for their cube cipher:

- Information entropy 7.999 bits per byte. For an 8-bit pixel, 8 bits is the value of a uniform random byte.
- NPCR 99.62 percent. NPCR is the fraction of pixels that change when one plaintext pixel changes.
- UACI 33.3 percent. UACI is the average size of those changes, as a fraction of the full 0–255 range.
- Mean squared error 10281.1, peak signal-to-noise ratio 8.07 dB, and mean absolute error 82.82, all between the plaintext and the ciphertext. Those numbers say the ciphertext does not look like the plaintext. They are not a quality score for the decrypted image.
- The ciphertext bitstream passes the NIST SP 800 statistical suite.
- Key space \(2^{4624}\).

Alexan, El Shabasy, et al. (2025) report the same family of checks: histogram, correlation of adjacent pixels, entropy, NPCR, UACI, and NIST tests. On a \(256 \times 256\) image their encryption takes 0.1602 seconds in the implementation they timed. They also claim a key space of \(2^{52822}\), which is the size of the parameter set they count as the key, not a key a person types.

Gao, Iu, et al. (2025a) and Gao, Wu, et al. (2025) describe the same goal without putting every number in the abstract: the ciphertext should have strong confusion and diffusion, and it should resist statistical and differential attacks. Differential resistance is what NPCR and UACI are for. Statistical resistance is what a flat histogram, a near-8 entropy, and a near-zero correlation of neighboring pixels are for.

Two checks in this literature are easy to confuse with the check this course needs.

The security numbers above ask whether the ciphertext looks random and whether a one-pixel change in the plaintext changes the ciphertext. They do not, by themselves, prove that decryption restores the image. For this project the reference check is exact: decrypting the ciphertext with the same key returns every original byte. That check can pass on a weak cipher and fail on a fast kernel that drifted from the CPU code. Both have to pass. The security numbers are what the report can later use to show that the chosen cipher behaves like the ciphers in this literature. They are not a substitute for byte-for-byte agreement between the CPU and the GPU.

The timing numbers in these papers are also not a template for the course table. Gao, Zhang, et al. (2025) report a reduction against their own sequential variant. Alexan, El Shabasy, et al. (2025) report a single encryption time on one image size, without a named CPU, a repeat count, or a median. Neither number is a GPU-versus-CPU speedup.

## What to take into the project

The cipher can stay simple enough to implement twice, once on the CPU and once in CUDA, and still sit in the same family as these papers.

A practical shape, taken from Gao, Zhang, et al. (2025) and from Alexan, Hosny, and Gabr (2025), is:

1. Expand the key into a keystream with a deterministic generator. A chaotic map is what these papers use. A counter-mode block cipher, as in the RC5 stage of Alexan, Youssef, et al. (2025), is the alternative that makes every block independent.
2. Apply a substitution or an XOR so that pixel values change.
3. Permute pixels, or permute inside fixed blocks.
4. Keep any step that reads the previous pixel inside a block, or drop that step. Do not make pixel \(n\) depend on pixel \(n-1\) across the whole image and then assign one GPU thread per pixel.

The memristive maps and the Hopfield networks in Gao, Iu, et al. (2025a) and Yu et al. (2025) are the most cited objects in this window. They are new dynamical systems with an encryption example attached. Reimplementing a new memristor map is a circuits paper. It does not make the CPU-versus-CUDA comparison clearer. Liu et al. (2025) add a neural-network detector in front of the cipher. That detector is a second algorithm. The course asks for one algorithm.

The first implementation should be the sequential cipher on one image, with decryption returning the original bytes. The CUDA version should use the same steps. The parallel split to copy is the one Gao, Zhang, et al. (2025) state in plain language: independent channels, and independent blocks inside a channel. The timing comparison comes after the outputs match, on more than one image size, with the host-to-device copy included in the GPU time.

## Papers that were close and were left out

These are recorded so the cutoff is visible. They are not part of the survey above.

First posted before 14 December 2024, even where the journal issue is dated 2025:

- Wang, Teng, Zhou, Yan, Xia, and Zhou, “A new 2D cross hyperchaotic Sine-modulation-Logistic map and its application in bit-level image encryption,” *Expert Systems with Applications*, 261, 125328. First online 12 September 2024. Crossref citations: 104. The scheme is bit-level zig-zag permutation plus cross-coupled diffusion. The diffusion is ordered, which is the serial case described above.
- Teng, Cao, and Liu, “Multi-image encryption algorithm based on a novel spatiotemporal chaotic system and dynamical chaotic trajectories,” *IEEE Transactions on Circuits and Systems for Video Technology*, 35(2), 1562–1575. First online 3 October 2024. Crossref citations: 99. Scramble inside each image, scramble across images, then diffuse each image.
- Lai and Hua, “Secure medical image encryption scheme for Healthcare IoT using novel hyperchaotic map and DNA cubes,” *Expert Systems with Applications*, 264, 125854. First online 23 November 2024. Crossref citations: 133.

Inside the date window, but under 50 Crossref citations:

- Ulutas (2025), “A novel memristor-based hyperchaotic hybrid encryption system with DNA for image encryption on the Jetson TX2,” *Scientific Reports*. Crossref citations: 23. This is the highest-cited GPU image-encryption paper the search returned inside the window.
- The 10 May 2025 survey “Survey of symmetric encryption techniques implemented over GPU platforms.” Crossref citations: 1.

## References

Alexan, W., El Shabasy, N. H., Ehab, N., & Maher, E. A. (2025). A secure and efficient image encryption scheme based on chaotic systems and nonlinear transformations. *Scientific Reports*. https://doi.org/10.1038/s41598-025-15794-z

Alexan, W., Hosny, K., & Gabr, M. (2025). A new fast multiple color image encryption algorithm. *Cluster Computing*. https://doi.org/10.1007/s10586-024-04919-0

Alexan, W., Youssef, M., Hussein, H. H., Ahmed, K. K., Hosny, K. M., Fathy, A., & Mansour, M. B. M. (2025). A new multiple image encryption algorithm using hyperchaotic systems, SVD, and modified RC5. *Scientific Reports*. https://doi.org/10.1038/s41598-025-92065-x

Gao, S., Iu, H. H.-C., Erkan, U., Simsek, C., Toktas, A., Cao, Y., Wu, R., Mou, J., Li, Q., & Wang, C. (2025a). A 3D memristive cubic map with dual discrete memristors: Design, implementation, and application in image encryption. *IEEE Transactions on Circuits and Systems for Video Technology, 35*(8), 7706–7718. https://doi.org/10.1109/TCSVT.2025.3545868

Gao, S., Wu, R., Iu, H. H.-C., Erkan, U., Cao, Y., Li, Q., Toktas, A., & Mou, J. (2025). Chaos-based video encryption techniques: A review. *Computer Science Review, 58*, 100816. https://doi.org/10.1016/j.cosrev.2025.100816

Gao, S., Zhang, Z., Iu, H. H.-C., Ding, S., Mou, J., Erkan, U., Toktas, A., Li, Q., Wang, C., & Cao, Y. (2025). A parallel color image encryption algorithm based on a 2-D logistic-Rulkov neuron map. *IEEE Internet of Things Journal, 12*(11), 18115–18124. https://doi.org/10.1109/JIOT.2025.3540097

Lai, Q., & Hua, H. (2025). Secure medical image encryption scheme for Healthcare IoT using novel hyperchaotic map and DNA cubes. *Expert Systems with Applications, 264*, 125854. https://doi.org/10.1016/j.eswa.2024.125854

Lai, Q., & Liu, Y. (2025). A family of image encryption schemes based on hyperchaotic system and cellular automata neighborhood. *Science China Technological Sciences, 68*(3). https://doi.org/10.1007/s11431-024-2678-7

Liu, B., Song, W., Zheng, M., Fu, C., Chen, J., & Wang, X. (2025). Semantically enhanced selective image encryption scheme with parallel computing. *Expert Systems with Applications, 279*, 127404. https://doi.org/10.1016/j.eswa.2025.127404

Teng, L., Cao, P., & Liu, Y. (2025). Multi-image encryption algorithm based on novel spatiotemporal chaotic system and dynamical chaotic trajectories. *IEEE Transactions on Circuits and Systems for Video Technology, 35*(2), 1562–1575. https://doi.org/10.1109/TCSVT.2024.3470110

Ulutas, H. (2025). A novel memristor-based hyperchaotic hybrid encryption system with DNA for image encryption on the Jetson TX2. *Scientific Reports*. https://doi.org/10.1038/s41598-025-21604-3

Wang, M., Teng, L., Zhou, W., Yan, X., Xia, Z., & Zhou, S. (2025). A new 2D cross hyperchaotic Sine-modulation-Logistic map and its application in bit-level image encryption. *Expert Systems with Applications, 261*, 125328. https://doi.org/10.1016/j.eswa.2024.125328

Yu, F., He, S., Yao, W., Cai, S., & Xu, Q. (2025). Bursting firings in memristive Hopfield neural network with image encryption and hardware implementation. *IEEE Transactions on Computer-Aided Design of Integrated Circuits and Systems*. https://doi.org/10.1109/TCAD.2025.3567878
