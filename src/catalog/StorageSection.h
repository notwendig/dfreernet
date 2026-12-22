/**
 * @file StorageSection.h
 * @brief Layout and items belonging to one storage section.
 */
#pragma once
#include "StorageItem.h"
#include <array>
#include <cstdint>
#include <map>
#include <vector>

namespace rnet {
/**
 * @brief Layout and items belonging to one storage section.
 */
struct StorageSection {
    /**
     * @brief Items retained by this instance.
     */
    std::vector<StorageItem> items;
    /**
     * @brief Fields retained by this instance.
     */
    std::array<std::uint32_t, 4> fields{};
};
} // namespace rnet
