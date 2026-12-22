/**
 * @file BlockReadState.h
 * @brief State of an observed repository block download.
 */
#pragma once
#include "StoredBlock.h"
#include "types.h"
#include <cstddef>
#include <cstdint>

namespace detail_ftd2xx {
/**
 * @brief State of an observed repository block download.
 */
struct BlockReadState {
    /**
     * @brief Active retained by this instance.
     */
    bool active = false;
    /**
     * @brief Awaiting final ack retained by this instance.
     */
    bool awaitingFinalAck = false;
    /**
     * @brief Block retained by this instance.
     */
    const StoredBlock *block = nullptr;
    /**
     * @brief Next segment retained by this instance.
     */
    std::uint32_t nextSegment = 1;
    /**
     * @brief Offset retained by this instance.
     */
    std::size_t offset = 0;
    /**
     * @brief Window retained by this instance.
     */
    unsigned window = 64;
};
} // namespace detail_ftd2xx
