/**
 * @file StdioReadTransport.h
 * @brief Line-oriented can transport restricted to the repository read policy.
 */
#pragma once
#include "types.h"
#include <filesystem>
#include <string>

namespace rnet::detail_can_stdio {
/**
 * @brief Line-oriented CAN transport restricted to the repository read policy.
 */
class StdioReadTransport final : public CanTransport {
    /**
     * @brief Log retained by this instance.
     */
    std::ofstream log_;
    /**
     * @brief Input retained by this instance.
     */
    std::string input_;
    /**
     * @brief Returns the record value.
     * @param prefix Prefix supplied by the caller.
     * @param frame CAN identifier and payload to process.
     * @return The record result.
     */
    static std::string record(const char *prefix, const CanFrame &frame);

  public:
    /**
     * @brief Constructs line-oriented can transport restricted to the repository read policy.
     * @param log Log supplied by the caller.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    explicit StdioReadTransport(const std::filesystem::path &log);
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void send(const CanFrame &frame) override;
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param frame CAN identifier and payload to process.
     * @param timeout_ms Maximum time to wait, in milliseconds.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    bool receive(CanFrame &frame, unsigned timeout_ms) override;
};
} // namespace rnet::detail_can_stdio
