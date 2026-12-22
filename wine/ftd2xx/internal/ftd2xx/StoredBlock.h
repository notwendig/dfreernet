/**
 * @file StoredBlock.h
 * @brief Recorded repository block and its addressing metadata.
 */
#pragma once
#include "types.h"
#include <array>
#include <cstdint>
#include <vector>

namespace detail_ftd2xx {
/**
 * @brief Recorded repository block and its addressing metadata.
 */
struct StoredBlock {
    /**
     * @brief Selector retained by this instance.
     */
    std::array<unsigned char, 4> selector{};
    /**
     * @brief Data retained by this instance.
     */
    std::vector<unsigned char> data;

    // Repository metadata for a block that has been committed by the
    // Programmer. ODI 0x89 is needed to reproduce the file header/checksum
    // during later reads. Legacy RNB1 state files do not contain this field.
    /**
     * @brief Value89 retained by this instance.
     */
    std::uint32_t value89 = 0;
    /**
     * @brief Value89 valid retained by this instance.
     */
    bool value89Valid = false;
};
} // namespace detail_ftd2xx
