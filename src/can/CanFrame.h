/**
 * @file CanFrame.h
 * @brief Classic can identifier and payload passed between transport endpoints.
 */
#pragma once
#include "../pe_image.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <initializer_list>

namespace rnet {
/**
 * @brief Classic CAN identifier and payload passed between transport endpoints.
 */
struct CanFrame {
    /**
     * @brief Id retained by this instance.
     */
    std::uint32_t id = 0;
    /**
     * @brief Data retained by this instance.
     */
    Bytes data;
};
} // namespace rnet
