/**
 * @file RnetDocument.h
 * @brief Version-3 r-net document preserving unknown fields and encoded metadata.
 */
#pragma once
#include "../pe_image.h"
#include "RepositoryFile.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Version-3 R-net document preserving unknown fields and encoded metadata.
 */
class RnetDocument {
  public:
    /**
     * @brief Header version retained by this instance.
     */
    std::uint32_t header_version = 0,
                  repository_version /**< @brief Repository version value or retained state. */ = 0;
    /**
     * @brief Comments retained by this instance.
     */
    std::vector<std::u16string> comments;
    /**
     * @brief Encoded comments retained by this instance.
     */
    std::vector<Bytes> encoded_comments;
    /**
     * @brief Metadata retained by this instance.
     */
    Bytes metadata;
    /**
     * @brief Files retained by this instance.
     */
    std::vector<RepositoryFile> files;
    /**
     * @brief Reads rnet document.
     * @param bytes Serialized input bytes; the caller retains ownership.
     * @return The read result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    static RnetDocument read(const Bytes &bytes);
    /**
     * @brief Serializes or transmits the validated data.
     * @return The write result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    Bytes write() const;
    /**
     * @brief Returns the crc16 value.
     * @param bytes Serialized input bytes; the caller retains ownership.
     * @param size Size of the input or requested range.
     * @param initial Initial checksum or state value.
     * @return The crc16 result.
     */
    static std::uint16_t crc16(const std::uint8_t *bytes, std::size_t size,
                               std::uint16_t initial = 0xffff);
};
} // namespace rnet
