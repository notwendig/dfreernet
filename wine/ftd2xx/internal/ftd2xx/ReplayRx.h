/**
 * @file ReplayRx.h
 * @brief Recorded receive frame and its relative replay delay.
 */
#pragma once
#include "types.h"
#include <array>
#include <cstdint>

namespace detail_ftd2xx {
/**
 * @brief Recorded receive frame and its relative replay delay.
 */
struct ReplayRx {
    /**
     * @brief Frame retained by this instance.
     */
    std::array<unsigned char, kFrameSize> frame{};
    /**
     * @brief Delay us retained by this instance.
     */
    std::uint64_t delayUs = 0;
};
} // namespace detail_ftd2xx
