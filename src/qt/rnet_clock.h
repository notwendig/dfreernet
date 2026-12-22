/**
 * @file rnet_clock.h
 * @brief Rnet clock operations.
 */
#pragma once

namespace rnet::qt {
struct RnetClockValue;
}

#include "RnetClockValue.h"
#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QTime>

namespace rnet::qt {
/**
 * @brief Rnet clock broadcast id shared by this implementation.
 */
constexpr quint32 rnetClockBroadcastId = 0x1c2c0000U;
/**
 * @brief Rnet clock set id shared by this implementation.
 */
constexpr quint32 rnetClockSetId = 0x1c2c0001U;

/**
 * @brief Decodes rnet clock frame.
 * @param canId Can id supplied by the caller.
 * @param payload Payload supplied by the caller.
 * @return The decode rnet clock frame result.
 */
RnetClockValue decodeRnetClockFrame(quint32 canId, const QByteArray &payload);
/**
 * @brief Encodes rnet clock time.
 * @param hostTime Host time supplied by the caller.
 * @return The encode rnet clock time result.
 */
QByteArray encodeRnetClockTime(const QDateTime &hostTime);
} // namespace rnet::qt
