/**
 * @file Status.h
 * @brief Ble control snapshot containing freshness, ownership and acknowledgement state.
 */
#pragma once
#include <QByteArray>
#include <QString>
#include <optional>

namespace attendant::ble {
/**
 * @brief BLE control snapshot containing freshness, ownership and acknowledgement state.
 */
struct Status { /**
                 * @brief Flags retained by this instance.
                 */
    quint8 flags = 0, mode /**< @brief Mode value or retained state. */ = 1,
           speed /**< @brief Speed value or retained state. */ = 20,
           axis /**< @brief Axis value or retained state. */ = 0,
           revision /**< @brief Revision value or retained state. */ =
               0; /**
                   * @brief X retained by this instance.
                   */
    int x = 0,
        y /**< @brief Y value or retained state. */ = 0; /**
                                                          * @brief Tick retained by this instance.
                                                          */
    quint32 tick = 0, generation /**< @brief Generation value or retained state. */ = 0,
            ack /**< @brief Ack value or retained state. */ = 0;
};
} // namespace attendant::ble
