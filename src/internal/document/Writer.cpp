/**
 * @file Writer.cpp
 * @brief Writer.
 */
#include "Writer.h"
#include "functions.h"

namespace rnet::detail_document {
void Writer::u8(std::uint8_t v) {
    bytes.push_back(v);
}

void Writer::u16(std::uint16_t v) {
    u8(v & 255);
    u8(v >> 8);
}

void Writer::u32(std::uint32_t v) {
    u16(v & 65535);
    u16(v >> 16);
}

void Writer::count(std::size_t n) {
    if (n > 10000000)
        throw std::runtime_error("Document count exceeds limit");
    if (n < 65535)
        u16(std::uint16_t(n));
    else {
        u16(65535);
        u32(std::uint32_t(n));
    }
}

void Writer::block(const Bytes &b) {
    count(b.size());
    bytes.insert(bytes.end(), b.begin(), b.end());
}

void Writer::string_length(std::size_t n) {
    if (n < 255)
        u8(std::uint8_t(n));
    else if (n < 65534) {
        u8(255);
        u16(std::uint16_t(n));
    } else {
        u8(255);
        u16(65535);
        u32(std::uint32_t(n));
    }
}

void Writer::string(const std::u16string &s) {
    // Preserve observed ANSI text for ASCII. Unicode form is canonical MFC.
    bool ascii = true;
    for (auto c : s)
        if (c > 127)
            ascii = false;
    if (!ascii) {
        u8(255);
        u16(65534);
    }
    string_length(s.size());
    for (auto c : s) {
        if (ascii)
            u8(std::uint8_t(c));
        else
            u16(c);
    }
}
} // namespace rnet::detail_document
