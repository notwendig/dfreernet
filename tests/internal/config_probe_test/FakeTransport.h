/**
 * @file FakeTransport.h
 * @brief In-memory can transport for configuration-reader tests.
 */
#pragma once
#include "types.h"

namespace detail_config_probe_test {
/**
 * @brief In-memory CAN transport for configuration-reader tests.
 */
struct FakeTransport : rnet::CanTransport {
    /**
     * @brief Pending retained by this instance.
     */
    rnet::CanFrame pending;
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     */
    void send(const rnet::CanFrame &frame) override;
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param frame CAN identifier and payload to process.
     * @param argument2 Argument2 supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     * @throws rnet::CanResponseTimeout If input validation or the underlying operation fails.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    bool receive(rnet::CanFrame &frame, unsigned argument2) override;
};
} // namespace detail_config_probe_test
