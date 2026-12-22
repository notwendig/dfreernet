/**
 * @file StorageItem.h
 * @brief Parameter identifier and byte width of a stored item.
 */
#pragma once
#include <array>
#include <cstdint>
#include <map>

namespace rnet {
/**
 * @brief Parameter identifier and byte width of a stored item.
 */
struct StorageItem { /**
                      * @brief Id retained by this instance.
                      */
    std::uint32_t id = 0, width /**< @brief Width value or retained state. */ = 0;
};
} // namespace rnet
