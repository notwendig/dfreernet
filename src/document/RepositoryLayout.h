/**
 * @file RepositoryLayout.h
 * @brief Read-only interpretation of the checksummed modern repository payload layout.
 */
#pragma once
#include "../pe_image.h"
#include "RepositorySection.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rnet {
/**
 * @brief Read-only interpretation of the checksummed modern repository payload layout.
 */
struct RepositoryLayout {
    /**
     * @brief Checksum retained by this instance.
     */
    std::uint16_t checksum = 0;
    /**
     * @brief Header size retained by this instance.
     */
    std::size_t header_size = 0;
    /**
     * @brief Sections retained by this instance.
     */
    std::array<std::vector<RepositorySection>, 2> sections;
    /**
     * @brief Stride retained by this instance.
     */
    std::array<std::size_t, 2> stride{};
    /**
     * @brief Reads repository layout.
     * @param data Input bytes or value data for the operation.
     * @return The read result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    static RepositoryLayout read(const Bytes &data);
    /**
     * @brief Returns offset for this repository layout.
     * @param group Storage or display group index.
     * @param instance Storage instance index.
     * @param section Storage section index.
     * @return The offset result.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::size_t offset(unsigned group, unsigned instance, unsigned section) const;
};
} // namespace rnet
