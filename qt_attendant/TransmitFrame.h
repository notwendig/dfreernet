/**
 * @file TransmitFrame.h
 * @brief Validated can record ready for nonblocking transmission.
 */
#pragma once
#include <QByteArray>
#include <QObject>
#include <QString>
#include <cstdint>

namespace attendant {
/**
 * @brief Validated CAN record ready for nonblocking transmission.
 */
struct TransmitFrame {
    /**
     * @brief Id retained by this instance.
     */
    std::uint32_t id = 0;
    /**
     * @brief Extended retained by this instance.
     */
    bool extended = false;
    /**
     * @brief Remote retained by this instance.
     */
    bool remote = false;
    /**
     * @brief Length retained by this instance.
     */
    unsigned char length = 0;
    /**
     * @brief Data retained by this instance.
     */
    QByteArray data;
};
} // namespace attendant
