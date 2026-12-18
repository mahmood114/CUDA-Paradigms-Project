#ifndef HEX_HPP
#define HEX_HPP

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>

// Reads exactly num_bytes bytes written as 2 * num_bytes hex digits.
// Used by both programs for the key and the nonce.
inline bool parse_hex(const std::string &text, uint8_t *out, size_t num_bytes)
{
    if (text.size() != 2 * num_bytes) {
        return false;
    }
    for (size_t i = 0; i < num_bytes; i++) {
        char pair[3] = { text[2 * i], text[2 * i + 1], '\0' };
        if (!isxdigit((unsigned char)pair[0]) || !isxdigit((unsigned char)pair[1])) {
            return false;
        }
        out[i] = (uint8_t)strtoul(pair, nullptr, 16);
    }
    return true;
}

#endif
