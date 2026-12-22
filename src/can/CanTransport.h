/**
 * @file CanTransport.h
 * @brief Abstract transport for bounded can request and response exchanges.
 */
#pragma once
#include "CanFrame.h"
#include <atomic>
#include <functional>
#include <initializer_list>

namespace rnet {
/**
 * @brief Abstract transport for bounded CAN request and response exchanges.
 */
class CanTransport {
  public:
    /**
     * @brief Releases the concrete transport through its polymorphic interface.
     */
    virtual ~CanTransport();
    /**
     * @brief Sends one frame using the concrete transport.
     * @param frame CAN identifier, flags and payload to transmit.
     * @throws std::runtime_error If the concrete transport cannot send the frame.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    virtual void send(const CanFrame &frame) = 0;
    /**
     * @brief Waits for one received frame until the timeout expires.
     * @param frame Receives the identifier, flags and payload on success.
     * @param timeout_ms Maximum time to wait, in milliseconds.
     * @retval true A frame was received and written to @p frame.
     * @retval false The timeout expired without a frame; callers must ignore @p frame.
     * @throws std::runtime_error If the concrete transport encounters an I/O error.
     */
    virtual bool receive(CanFrame &frame, unsigned timeout_ms) = 0;
};
} // namespace rnet
