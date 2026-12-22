/**
 * @file PostWriteState.h
 * @brief Verification state after a completed repository write.
 */
#pragma once
#include "types.h"
#include <array>
#include <cstdint>

namespace detail_ftd2xx {
/**
 * @brief Verification state after a completed repository write.
 */
struct PostWriteState {
    /**
     * @brief Active retained by this instance.
     */
    bool active = false;
    /**
     * @brief Selector retained by this instance.
     */
    std::array<unsigned char, 4> selector{};
    /**
     * @brief Size retained by this instance.
     */
    std::uint32_t size = 0;
    /**
     * @brief Value89 retained by this instance.
     */
    std::uint32_t value89 = 0;
    /**
     * @brief Value89 valid retained by this instance.
     */
    bool value89Valid = false;
    /**
     * @brief Value88 retained by this instance.
     */
    std::array<unsigned char, 4> value88{};
    /**
     * @brief Value88 valid retained by this instance.
     */
    bool value88Valid = false;
    /**
     * @brief Checksum served retained by this instance.
     */
    bool checksumServed = false;
};
} // namespace detail_ftd2xx
