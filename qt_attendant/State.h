/**
 * @file State.h
 * @brief Confirmed bgm output state and the reason motion is enabled or blocked.
 */
#pragma once
#include "attendant_state.h"
#include <cstdint>

namespace attendant {
/**
 * @brief Confirmed BGM output state and the reason motion is enabled or blocked.
 */
struct State {
    /**
     * @brief X retained by this instance.
     */
    int x = 0, y /**< @brief Y value or retained state. */ = 0,
        limit /**< @brief Limit value or retained state. */ = 20;
    /**
     * @brief Linked retained by this instance.
     */
    bool linked = false, power /**< @brief Power value or retained state. */ = false,
         attendant /**< @brief Attendant value or retained state. */ = false,
         held /**< @brief Held value or retained state. */ = false;
    /**
     * @brief Reason retained by this instance.
     */
    Reason reason = Reason::LinkLost;
};
} // namespace attendant
