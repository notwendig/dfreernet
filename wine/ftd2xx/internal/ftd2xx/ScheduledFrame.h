/**
 * @file ScheduledFrame.h
 * @brief Queued dongle frame with its delivery time.
 */
#pragma once
#include "types.h"
#include <array>
#include <cstdint>

namespace detail_ftd2xx {
/**
 * @brief Queued dongle frame with its delivery time.
 */
struct ScheduledFrame {
    /**
     * @brief Due us retained by this instance.
     */
    std::uint64_t dueUs = 0;
    /**
     * @brief Frame retained by this instance.
     */
    std::array<unsigned char, kFrameSize> frame{};
};
} // namespace detail_ftd2xx
