/**
 * @file attendant_state.h
 * @brief Attendant state operations.
 */
#pragma once

namespace attendant {
struct Input;

struct State;

class AttendantState;
} // namespace attendant

#include <cstdint>

namespace attendant {
// Intent and state for the bench emulator, not an implemented R-net DAT driver.

/** @brief Supported states or choices for reason. */
enum class Reason {
    /** @brief Ready state or value. */ Ready,
    /** @brief Passenger state or value. */ Passenger,
    /** @brief Attendant state or value. */ Attendant,
    /** @brief Moving state or value. */ Moving,
    /** @brief Center first state or value. */ CenterFirst,
    /** @brief Release first state or value. */ ReleaseFirst,
    /** @brief Power off state or value. */ PowerOff,
    /** @brief Stopped state or value. */ Stopped,
    /** @brief Link lost state or value. */ LinkLost,
    /** @brief Timeout state or value. */ Timeout,
    /** @brief Focus lost state or value. */ FocusLost,
    /** @brief Limit changed state or value. */ LimitChanged
};

} // namespace attendant
