#ifndef IMAGE_HPP
#define IMAGE_HPP

#include <cstdint>
#include <string>
#include <vector>

// An 8-bit image. Pixels are stored row by row; for color images the
// R, G and B bytes of one pixel are next to each other.
struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;              // 1 = grayscale (P5), 3 = color (P6)
    std::vector<uint8_t> pixels;   // width * height * channels bytes
};

// Binary PGM (P5) and PPM (P6) with max value 255.
// On failure they return false and put a short reason in `error`.
bool load_ppm(const std::string &path, Image &image, std::string &error);
bool save_ppm(const std::string &path, const Image &image, std::string &error);

#endif
