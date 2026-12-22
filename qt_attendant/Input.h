/**
 * @file Input.h
 * @brief Operator intent for the bounded bgm state machine.
 */
#pragma once
#include <cstdint>

namespace attendant {
/**
 * @brief Operator intent for the bounded BGM state machine.
 */
struct Input {
    // limit stores drive-speed percentage; it never scales joystick travel.
    /**
     * @brief X retained by this instance.
     */
    int x = 0, y /**< @brief Y value or retained state. */ = 0,
        limit /**< @brief Limit value or retained state. */ = 20;
    /**
     * @brief Power retained by this instance.
     */
    bool power = true, attendant /**< @brief Attendant value or retained state. */ = false,
         hold /**< @brief Hold value or retained state. */ = false;
    /**
     * @brief Request retained by this instance.
     */
    std::uint32_t request = 0;
};
} // namespace attendant
