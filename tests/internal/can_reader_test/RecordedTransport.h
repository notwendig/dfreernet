/**
 * @file RecordedTransport.h
 * @brief Deterministic can fixture consuming an expected request/response script.
 */
#pragma once
#include "Entry.h"
#include "types.h"
#include <atomic>
#include <cstddef>
#include <vector>

/**
 * @brief Deterministic CAN fixture consuming an expected request/response script.
 */
struct RecordedTransport : CanTransport {
    /**
     * @brief Entries retained by this instance.
     */
    std::vector<Entry> entries; /**
                                 * @brief Position retained by this instance.
                                 */
    std::size_t position = 0;
    /**
     * @brief Cancel after acquire retained by this instance.
     */
    std::atomic<bool> *cancel_after_acquire = nullptr;
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void send(const CanFrame &frame) override;
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param frame CAN identifier and payload to process.
     * @param argument2 Argument2 supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    bool receive(CanFrame &frame, unsigned argument2) override;
};
