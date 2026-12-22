/**
 * @file BatteryStatus.h
 * @brief Can battery decoder with startup reset and telemetry expiry.
 */
#pragma once
#include <QByteArray>
#include <QtGlobal>

namespace attendant {
/**
 * @brief CAN battery decoder with startup reset and telemetry expiry.
 */
class BatteryStatus {
  public:
    /**
     * @brief Frame id retained by this instance.
     */
    static constexpr quint32 frameId = 0x1c0c0300;
    /**
     * @brief Stale after ms retained by this instance.
     */
    static constexpr qint64 staleAfterMs = 5000;
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Performs power off for battery status.
     */
    void powerOff();
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     */
    void receive(quint32 id, const QByteArray &data, qint64 now);
    /**
     * @brief Returns percent for this battery status.
     * @param now Monotonic current time in milliseconds.
     * @return The percent result.
     */
    int percent(qint64 now) const;

  private:
    /**
     * @brief Percent retained by this instance.
     */
    int percent_ = -1;
    /**
     * @brief Received retained by this instance.
     */
    qint64 received_ = -1;
    /**
     * @brief Sleeping retained by this instance.
     */
    bool sleeping_ = false;
};
} // namespace attendant
