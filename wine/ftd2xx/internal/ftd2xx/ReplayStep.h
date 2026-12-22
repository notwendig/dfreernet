/**
 * @file ReplayStep.h
 * @brief One recorded request and its scheduled response frames.
 */
#pragma once
#include "ReplayRx.h"
#include "types.h"
#include <array>
#include <vector>

namespace detail_ftd2xx {
/**
 * @brief One recorded request and its scheduled response frames.
 */
struct ReplayStep {
    /**
     * @brief Tx retained by this instance.
     */
    std::array<unsigned char, kFrameSize> tx{};
    /**
     * @brief Rx retained by this instance.
     */
    std::vector<ReplayRx> rx;
};
} // namespace detail_ftd2xx
