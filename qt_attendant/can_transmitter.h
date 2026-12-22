/**
 * @file can_transmitter.h
 * @brief Can transmitter operations.
 */
#pragma once

namespace attendant {
struct TransmitFrame;

class CanTransmitter;
} // namespace attendant

#include "TransmitFrame.h"
#include <QByteArray>
#include <QObject>
#include <QString>
#include <cstdint>

namespace attendant {

// Classic SocketCAN frame syntax: 123#0102, 02000300#0000, 123#R8.
/**
 * @brief Parses transmit frame.
 * @param text Input or display text.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool parse_transmit_frame(const QString &text, TransmitFrame &frame);

} // namespace attendant
