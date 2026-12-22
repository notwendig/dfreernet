/**
 * @file StorageGroup.h
 * @brief Storage sections grouped under a controller repository entry.
 */
#pragma once
#include "StorageSection.h"
#include <array>
#include <cstdint>
#include <map>

namespace rnet {
/**
 * @brief Storage sections grouped under a controller repository entry.
 */
struct StorageGroup {
    /**
     * @brief Sections retained by this instance.
     */
    std::array<StorageSection, 7> sections;
    /**
     * @brief Instances retained by this instance.
     */
    std::uint32_t instances = 0, stride /**< @brief Stride value or retained state. */ = 0,
                  last_section /**< @brief Last section value or retained state. */ = 0;
    /**
     * @brief Offsets retained by this instance.
     */
    std::array<std::uint32_t, 7> offsets{};
};
} // namespace rnet
