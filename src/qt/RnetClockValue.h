/**
 * @file RnetClockValue.h
 * @brief Clock fields decoded from controller telemetry.
 */
#pragma once
#include <QByteArray>
#include <QDate>
#include <QDateTime>
#include <QTime>

namespace rnet::qt {
/**
 * @brief Clock fields decoded from controller telemetry.
 */
struct RnetClockValue {
    /**
     * @brief Date retained by this instance.
     */
    QDate date;
    /**
     * @brief Time retained by this instance.
     */
    QTime time;
    /**
     * @brief Reports whether valid.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool isValid() const;
};
} // namespace rnet::qt
