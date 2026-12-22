/**
 * @file PredefinedEditor.h
 * @brief Catalog-supplied editor choices and parameter bindings.
 */
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <string>

namespace rnet {
/**
 * @brief Catalog-supplied editor choices and parameter bindings.
 */
struct PredefinedEditor {
    /**
     * @brief Id retained by this instance.
     */
    std::uint32_t id = 0, flags /**< @brief Flags value or retained state. */ = 0,
                  kind /**< @brief Kind value or retained state. */ = 0,
                  count /**< @brief Count value or retained state. */ = 0,
                  extra /**< @brief Extra value or retained state. */ = 0;
    /**
     * @brief Name retained by this instance.
     */
    std::u16string name;
    /**
     * @brief Mapped retained by this instance.
     */
    bool mapped = false;
    /**
     * @brief Labels retained by this instance.
     */
    std::array<std::u16string, 33> labels;
    /**
     * @brief Values retained by this instance.
     */
    std::array<std::uint32_t, 33> values{};
};
} // namespace rnet
