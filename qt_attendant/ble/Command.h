/**
 * @file Command.h
 * @brief Typed ble operation with sequence, generation and bounded input values.
 */
#pragma once
#include "../ble_protocol.h"
#include <QByteArray>
#include <QString>
#include <optional>

namespace attendant::ble {
/**
 * @brief Typed BLE operation with sequence, generation and bounded input values.
 */
struct Command {         /**
                          * @brief Operation retained by this instance.
                          */
    Operation operation; /**
                          * @brief Sequence retained by this instance.
                          */
    quint32 sequence = 0, tick /**< @brief Tick value or retained state. */ = 0,
            generation /**< @brief Generation value or retained state. */ =
                0; /**
                    * @brief X retained by this instance.
                    */
    int x = 0, y /**< @brief Y value or retained state. */ = 0,
        speed /**< @brief Speed value or retained state. */ = 0;
};
} // namespace attendant::ble
