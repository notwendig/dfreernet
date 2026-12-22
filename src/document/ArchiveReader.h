/**
 * @file ArchiveReader.h
 * @brief Bounds-checked reader for mfc-style archive primitives and strings.
 */
#pragma once
#include "../pe_image.h"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

namespace rnet {
/**
 * @brief Bounds-checked reader for MFC-style archive primitives and strings.
 */
class ArchiveReader {
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    const Bytes &bytes_;
    /**
     * @brief Position retained by this instance.
     */
    std::size_t position_ = 0;
    /**
     * @brief Checks that the requested byte range is present before advancing the reader.
     * @param n Number of bytes or elements.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void need(std::size_t n) const;
    /**
     * @brief Decodes the archive string-length prefix and its Unicode marker.
     * @param unicode Unicode supplied by the caller.
     * @return The string length result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::uint32_t string_length(bool &unicode);

  public:
    /**
     * @brief Constructs bounds-checked reader for mfc-style archive primitives and strings.
     * @param b Input byte buffer or primitive value.
     * @param p P supplied by the caller.
     */
    explicit ArchiveReader(const Bytes &b, std::size_t p = 0);
    /**
     * @brief Returns position for this archive reader.
     * @return The position result.
     */
    std::size_t position() const;
    /**
     * @brief Advances over a bounds-checked byte range.
     * @param n Number of bytes or elements.
     */
    void skip(std::size_t n);
    /**
     * @brief Reads the next unsigned byte.
     * @return The u8 result.
     */
    std::uint8_t u8();
    /**
     * @brief Reads and validates the next archive Boolean.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    bool boolean();
    /**
     * @brief Reads the next little-endian 16-bit value.
     * @return The u16 result.
     */
    std::uint16_t u16();
    /**
     * @brief Reads the next little-endian 32-bit value.
     * @return The u32 result.
     */
    std::uint32_t u32();
    /**
     * @brief Decodes a bounded archive count.
     * @return The count result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::uint32_t count();
    /**
     * @brief Reads a bounded ANSI or UTF-16 archive string and advances the cursor.
     * @return The string result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::u16string string();
};
} // namespace rnet
