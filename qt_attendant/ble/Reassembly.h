/**
 * @file Reassembly.h
 * @brief Ordered assembler for bounded, numbered ble metadata fragments.
 */
#pragma once
#include <QByteArray>
#include <QString>
#include <optional>

namespace attendant::ble {
/**
 * @brief Ordered assembler for bounded, numbered BLE metadata fragments.
 */
class Reassembly {
  public:
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param packet Packet supplied by the caller.
     * @param now Monotonic current time in milliseconds.
     * @return The receive result.
     */
    std::optional<QByteArray> receive(const QByteArray &packet, qint64 now);
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();

  private:
    /**
     * @brief Data retained by this instance.
     */
    QByteArray data_;
    /**
     * @brief Next retained by this instance.
     */
    int next_ = 0, count_ /**< @brief Count value or retained state. */ = 0;
    /**
     * @brief Message retained by this instance.
     */
    quint16 message_ = 0;
    /**
     * @brief Deadline retained by this instance.
     */
    qint64 deadline_ = 0;
};
} // namespace attendant::ble
