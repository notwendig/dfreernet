/**
 * @file RepositorySection.h
 * @brief Offset, instance count and stride of one modern repository section.
 */
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace rnet {
/**
 * @brief Offset, instance count and stride of one modern repository section.
 */
struct RepositorySection {
    /**
     * @brief Instances retained by this instance.
     */
    std::uint8_t instances = 0, stride /**< @brief Stride value or retained state. */ = 0;
    /**
     * @brief Offset retained by this instance.
     */
    std::size_t offset = 0;
    /**
     * @brief Returns size for this repository section.
     * @return The size result.
     */
    std::size_t size() const;
};
} // namespace rnet
