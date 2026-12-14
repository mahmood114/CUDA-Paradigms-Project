#include "image.hpp"

#include <cctype>
#include <fstream>

// Refuse images over 1 GiB. That is far larger than any test image, and it
// keeps the number of 16-byte blocks well inside the 32-bit block counter.
static const uint64_t max_image_bytes = 1ull << 30;

// Reads the next number in a PPM header, skipping whitespace and # comments.
static bool read_header_number(std::ifstream &file, int &value)
{
    while (true) {
        int c = file.peek();
        if (c == '#') {
            std::string comment;
            std::getline(file, comment);
        } else if (c != EOF && isspace(c)) {
            file.get();
        } else {
            break;
        }
    }
    file >> value;
    return !file.fail();
}

bool load_ppm(const std::string &path, Image &image, std::string &error)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        error = "cannot open " + path;
        return false;
    }

    std::string magic;
    file >> magic;
    int channels;
    if (magic == "P5") {
        channels = 1;
    } else if (magic == "P6") {
        channels = 3;
    } else {
        error = path + " is not a binary PGM/PPM file (expected P5 or P6)";
        return false;
    }

    int width, height, max_value;
    if (!read_header_number(file, width) || !read_header_number(file, height) ||
        !read_header_number(file, max_value)) {
        error = path + " has a broken header";
        return false;
    }
    if (width <= 0 || height <= 0) {
        error = path + " has a zero or negative width or height";
        return false;
    }
    if (max_value != 255) {
        error = path + " is not 8 bits per channel (max value must be 255)";
        return false;
    }

    uint64_t size = (uint64_t)width * height * channels;
    if (size > max_image_bytes) {
        error = path + " is larger than 1 GiB";
        return false;
    }

    // Exactly one whitespace byte separates the header from the pixel data.
    file.get();

    image.pixels.resize((size_t)size);
    file.read((char *)image.pixels.data(), (std::streamsize)size);
    if ((uint64_t)file.gcount() != size) {
        error = path + " is truncated: expected " + std::to_string(size) +
                " pixel bytes, found " + std::to_string(file.gcount());
        return false;
    }

    image.width = width;
    image.height = height;
    image.channels = channels;
    return true;
}

bool save_ppm(const std::string &path, const Image &image, std::string &error)
{
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        error = "cannot create " + path;
        return false;
    }

    file << (image.channels == 1 ? "P5" : "P6") << "\n"
         << image.width << " " << image.height << "\n255\n";
    file.write((const char *)image.pixels.data(), (std::streamsize)image.pixels.size());

    if (!file) {
        error = "could not write all of " + path;
        return false;
    }
    return true;
}
