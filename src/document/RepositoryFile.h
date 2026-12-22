/**
 * @file RepositoryFile.h
 * @brief Versioned repository entry with preserved header fields and payload bytes.
 */
#pragma once
#include "../pe_image.h"
#include <array>
#include <cstdint>

namespace rnet {
/**
 * @brief Versioned repository entry with preserved header fields and payload bytes.
 */
struct RepositoryFile {
    /**
     * @brief Id retained by this instance.
     */
    std::uint32_t id = 0, version /**< @brief Version value or retained state. */ = 0;
    /**
     * @brief Field58 retained by this instance.
     */
    std::uint16_t field58 = 0, field5a /**< @brief Field5a value or retained state. */ = 0;
    /**
     * @brief Field5c retained by this instance.
     */
    std::uint32_t field5c = 0;
    /**
     * @brief Data retained by this instance.
     */
    Bytes data;
};
} // namespace rnet
