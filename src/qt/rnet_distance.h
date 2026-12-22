/**
 * @file rnet_distance.h
 * @brief Rnet distance operations.
 */
#pragma once

namespace rnet::qt {
struct RnetDistanceValue;
}

#include "RnetDistanceValue.h"
#include <QByteArray>
#include <QtGlobal>

namespace rnet::qt {
/**
 * @brief Rnet distance broadcast id shared by this implementation.
 */
constexpr quint32 rnetDistanceBroadcastId = 0x1c300204U;
/**
 * @brief Rnet clear trip id shared by this implementation.
 */
constexpr quint32 rnetClearTripId = 0x18300f05U;
/**
 * @brief Rnet clear total id shared by this implementation.
 */
constexpr quint32 rnetClearTotalId = 0x18300f06U;

/**
 * @brief Decodes rnet distance frame.
 * @param canId Can id supplied by the caller.
 * @param payload Payload supplied by the caller.
 * @return The decode rnet distance frame result.
 */
RnetDistanceValue decodeRnetDistanceFrame(quint32 canId, const QByteArray &payload);
} // namespace rnet::qt
