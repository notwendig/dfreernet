/**
 * @file seating_selection.h
 * @brief Seating selection operations.
 */
#pragma once

namespace attendant {
class SeatingSelection;
}

#include <QByteArray>
#include <QSet>
#include <QtGlobal>

namespace attendant {
/** @brief Supported states or choices for seat axis. */
enum class SeatAxis { /** @brief Unknown state or value. */ Unknown = -1,
                      /** @brief Lift state or value. */ Lift,
                      /** @brief Backrest state or value. */ Backrest,
                      /** @brief Tilt state or value. */ Tilt,
                      /** @brief Legrest state or value. */ Legrest,
                      /** @brief Leg length state or value. */ LegLength,
                      /** @brief Right footplate state or value. */ RightFootplate,
                      /** @brief Left footplate state or value. */ LeftFootplate,
                      /** @brief Function5 state or value. */ Function5,
                      /** @brief Function6 state or value. */ Function6,
                      /** @brief Function7 state or value. */ Function7,
                      /** @brief Function8 state or value. */ Function8,
                      /** @brief Function9 state or value. */ Function9,
                      /** @brief Function10 state or value. */ Function10,
                      /** @brief Function11 state or value. */ Function11,
                      /** @brief Function12 state or value. */ Function12,
                      /** @brief Function13 state or value. */ Function13 };
/**
 * @brief Returns the seat axis from code value.
 * @param code Protocol code or raw value.
 * @return The seat axis from code result.
 */
SeatAxis seatAxisFromCode(unsigned code);
/**
 * @brief Returns the seat axis code value.
 * @param axis Confirmed or requested seating axis.
 * @return The seat axis code result.
 */
unsigned seatAxisCode(SeatAxis axis);
// Receive-only decoder for the captured slot-4 seating display transaction.
// These are selected function codes, never actuator position measurements.

/**
 * @brief Returns the seat axis name value.
 * @param axis Confirmed or requested seating axis.
 * @return The seat axis name result.
 */
const char *seatAxisName(SeatAxis axis);
} // namespace attendant
