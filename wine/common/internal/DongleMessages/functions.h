/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "types.h"

namespace dongle_recovered {
/**
 * @brief Encodes led timeout.
 * @param data Input bytes or value data for the operation.
 * @param base Base supplied by the caller.
 * @param value Value to read, display or apply.
 */
void EncodeLedTimeout(std::array<std::uint8_t, CUSBMsg::DATA_LENGTH> &data, std::size_t base,
                      std::uint16_t value);
} // namespace dongle_recovered
