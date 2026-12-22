/**
 * @file BlockWriteState.h
 * @brief State of a validated repository block upload.
 */
#pragma once
#include "types.h"
#include <array>
#include <cstdint>
#include <vector>

namespace detail_ftd2xx {
/**
 * @brief State of a validated repository block upload.
 */
struct BlockWriteState {
    /**
     * @brief Armed retained by this instance.
     */
    bool armed = false;
    /**
     * @brief Receiving retained by this instance.
     */
    bool receiving = false;
    /**
     * @brief Awaiting final ack retained by this instance.
     */
    bool awaitingFinalAck = false;
    /**
     * @brief Selector retained by this instance.
     */
    std::array<unsigned char, 4> selector{};
    /**
     * @brief Expected size retained by this instance.
     */
    std::uint32_t expectedSize = 0;
    /**
     * @brief Data retained by this instance.
     */
    std::vector<unsigned char> data;
    /**
     * @brief Last segment retained by this instance.
     */
    std::uint32_t lastSegment = 0;
    /**
     * @brief Window retained by this instance.
     */
    unsigned window = 64;
    /**
     * @brief Segments since ack retained by this instance.
     */
    unsigned segmentsSinceAck = 0;
};
} // namespace detail_ftd2xx
