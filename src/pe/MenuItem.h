/**
 * @file MenuItem.h
 * @brief Recursive windows menu item with its identifier, flags and child entries.
 */
#pragma once
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace rnet {
/**
 * @brief Recursive Windows menu item with its identifier, flags and child entries.
 */
struct MenuItem { /**
                   * @brief Flags retained by this instance.
                   */
    std::uint16_t flags = 0, id /**< @brief Id value or retained state. */ =
                                 0; /**
                                     * @brief Text retained by this instance.
                                     */
    std::u16string text;            /**
                                     * @brief Children retained by this instance.
                                     */
    std::vector<MenuItem> children;
};
} // namespace rnet
