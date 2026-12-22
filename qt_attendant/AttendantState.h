/**
 * @file AttendantState.h
 * @brief Neutral-barrier and input-watchdog state machine for the bgm emulator.
 */
#pragma once
#include "Input.h"
#include "State.h"
#include "attendant_state.h"
#include <cstdint>

namespace attendant {
/**
 * @brief Neutral-barrier and input-watchdog state machine for the BGM emulator.
 */
class AttendantState {
  public:
    /**
     * @brief Timeout ms retained by this instance.
     */
    static constexpr int timeoutMs = 250;
    /**
     * @brief Starts a fresh input session with output neutral until the required barriers are met.
     * @param now Monotonic current time in milliseconds.
     */
    void beginSession(std::int64_t now);
    /**
     * @brief Ends the input session and clears permission to produce motion.
     * @param reason Reason for the state transition.
     */
    void endSession(Reason reason = Reason::LinkLost);
    /**
     * @brief Validates and applies the supplied input without bypassing the state barriers.
     * @param input Input supplied by the caller.
     * @param now Monotonic current time in milliseconds.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool apply(const Input &input, std::int64_t now);
    /**
     * @brief Performs tick for attendant state.
     * @param now Monotonic current time in milliseconds.
     */
    void tick(std::int64_t now);
    /**
     * @brief Clears active input and requires the appropriate neutral or release barrier.
     * @param reason Reason for the state transition.
     */
    void stop(Reason reason = Reason::Stopped);
    /**
     * @brief Returns state for this attendant state.
     * @return The state result.
     */
    const State &state() const;

  private:
    /**
     * @brief State retained by this instance.
     */
    State state_;
    /**
     * @brief Last request retained by this instance.
     */
    std::uint32_t lastRequest_ = 0;
    /**
     * @brief Last input retained by this instance.
     */
    std::int64_t lastInput_ = 0;
    /**
     * @brief Input fresh retained by this instance.
     */
    bool inputFresh_ = false,
         releaseRequired_ /**< @brief Release required value or retained state. */ = true;
};
} // namespace attendant
