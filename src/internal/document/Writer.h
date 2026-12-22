/**
 * @file Writer.h
 * @brief Writer.
 */
#pragma once
#include "../../pe_image.h"
#include "types.h"
#include <cstddef>
#include <cstdint>
#include <string>

namespace rnet::detail_document {
/**
 * @brief Writer for the preserved MFC-style document archive encoding.
 */
class Writer {
  public:
    /**
     * @brief Bytes retained by this instance.
     */
    Bytes bytes;
    /**
     * @brief Appends one unsigned byte.
     * @param v Value to encode or apply.
     */
    void u8(std::uint8_t v);
    /**
     * @brief Appends one little-endian 16-bit value.
     * @param v Value to encode or apply.
     */
    void u16(std::uint16_t v);
    /**
     * @brief Appends one little-endian 32-bit value.
     * @param v Value to encode or apply.
     */
    void u32(std::uint32_t v);
    /**
     * @brief Encodes a bounded archive count.
     * @param n Number of bytes or elements.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void count(std::size_t n);
    /**
     * @brief Performs block for writer.
     * @param b Input byte buffer or primitive value.
     */
    void block(const Bytes &b);
    /**
     * @brief Decodes the archive string-length prefix and its Unicode marker.
     * @param n Number of bytes or elements.
     */
    void string_length(std::size_t n);
    /**
     * @brief Performs string for writer.
     * @param s S supplied by the caller.
     */
    void string(const std::u16string &s);
};
} // namespace rnet::detail_document
