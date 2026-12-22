/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "types.h"

namespace attendant::ble::detail_ble_protocol {
/**
 * @brief Performs put for the current operation.
 * @param data Input bytes or value data for the operation.
 * @param offset Offset supplied by the caller.
 * @param value Value to read, display or apply.
 */
void put(QByteArray &data, int offset, quint32 value);
} // namespace attendant::ble::detail_ble_protocol

namespace attendant::ble::detail_ble_protocol {
/**
 * @brief Returns the get value.
 * @param data Input bytes or value data for the operation.
 * @param offset Offset supplied by the caller.
 * @return The get result.
 */
quint32 get(const QByteArray &data, int offset);
} // namespace attendant::ble::detail_ble_protocol
