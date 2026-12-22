/**
 * @file StorageMap.h
 * @brief Validated mapping between catalog parameters and repository byte layouts.
 */
#pragma once
#include "StorageGroup.h"
#include <array>
#include <cstdint>
#include <map>
#include <string>

namespace rnet {
/**
 * @brief Validated mapping between catalog parameters and repository byte layouts.
 */
struct StorageMap {
    /**
     * @brief Id retained by this instance.
     */
    std::uint32_t id = 0, version /**< @brief Version value or retained state. */ = 0;
    /**
     * @brief Name retained by this instance.
     */
    std::u16string name;
    /**
     * @brief Groups retained by this instance.
     */
    std::array<StorageGroup, 2> groups;
};
} // namespace rnet
