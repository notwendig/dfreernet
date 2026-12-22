/**
 * @file SocketCanReadTransport.h
 * @brief Socketcan transport enforcing the selected repository request policy.
 */
#pragma once
#include "InterfaceLease.h"
#include "types.h"
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace rnet::detail_can_socket {
/**
 * @brief SocketCAN transport enforcing the selected repository request policy.
 */
class SocketCanReadTransport : public CanTransport {
    /**
     * @brief Fd retained by this instance.
     */
    int fd_ = -1;
    /**
     * @brief Lease retained by this instance.
     */
    std::unique_ptr<InterfaceLease> lease_;
    /**
     * @brief Log retained by this instance.
     */
    std::ofstream log_;
    /**
     * @brief Pid68 retained by this instance.
     */
    bool pid68_ = false;
    /**
     * @brief Permitted node retained by this instance.
     */
    unsigned permittedNode_ = 2;
    /**
     * @brief Permitted retained by this instance.
     */
    RepositoryFile permitted_;
    /**
     * @brief Payload crc retained by this instance.
     */
    std::uint16_t payloadCrc_ = 0,
                  identityCrc_ /**< @brief Identity crc value or retained state. */ = 0;
    /**
     * @brief Returns permitted for this socket can read transport.
     * @param frame CAN identifier and payload to process.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool permitted(const CanFrame &frame) const;
    /**
     * @brief Performs record for socket can read transport.
     * @param direction Direction supplied by the caller.
     * @param frame CAN identifier and payload to process.
     */
    void record(const char *direction, const CanFrame &frame);
    /**
     * @brief Returns the allowed value.
     * @param frame CAN identifier and payload to process.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    static bool allowed(const CanFrame &frame);

  public:
    /**
     * @brief Constructs socketcan transport enforcing the selected repository request policy.
     * @param interface SocketCAN interface name.
     * @param log Log supplied by the caller.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    SocketCanReadTransport(const std::string &interface, const std::filesystem::path &log);
    /**
     * @brief Performs permit pid68 for socket can read transport.
     * @param before Original verified document or repository entry.
     * @param after Requested replacement document or repository entry.
     * @param node Controller node identifier.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void permitPid68(const RepositoryFile &before, const RepositoryFile &after, unsigned node = 2);
    /**
     * @brief Releases the resources owned by this socket can read transport instance.
     */
    ~SocketCanReadTransport() override;
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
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
} // namespace rnet::detail_can_socket
