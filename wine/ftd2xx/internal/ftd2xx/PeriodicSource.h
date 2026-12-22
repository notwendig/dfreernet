/**
 * @file PeriodicSource.h
 * @brief Periodic source used by the bounded replay scheduler.
 */
#pragma once
#include "types.h"
#include <array>
#include <cstdint>

namespace detail_ftd2xx {
/**
 * @brief Periodic source used by the bounded replay scheduler.
 */
struct PeriodicSource {
    /**
     * @brief Can id retained by this instance.
     */
    std::uint32_t canId = 0;
    /**
     * @brief Interval us retained by this instance.
     */
    std::uint64_t intervalUs = 0;
    /**
     * @brief Next due us retained by this instance.
     */
    std::uint64_t nextDueUs = 0;
    /**
     * @brief Frame retained by this instance.
     */
    std::array<unsigned char, kFrameSize> frame{};
    /**
     * @brief Active retained by this instance.
     */
    bool active = false;
};
} // namespace detail_ftd2xx
