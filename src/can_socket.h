/**
 * @file can_socket.h
 * @brief Can socket operations.
 */
#pragma once
#include "can/CanFrame.h"
#include "can/CanRepositoryReader.h"
#include "can/CanResponseTimeout.h"
#include "can/CanTransport.h"
#include "can/PopRejected.h"
#include "can/RepositoryAcquireRejected.h"
#include "can_reader.h"
#include <memory>

namespace rnet {
// Separate bounded capability for the single verified PID68 0/1 -> 1 plan.
// Validates each data segment and metadata value; no arbitrary CAN writes.
/**
 * @brief Opens can pid68 transport.
 * @param interface SocketCAN interface name.
 * @param log Log supplied by the caller.
 * @param before Original verified document or repository entry.
 * @param after Requested replacement document or repository entry.
 * @return The open can pid68 transport result.
 */
std::unique_ptr<CanTransport> open_can_pid68_transport(const std::string &interface,
                                                       const std::filesystem::path &log,
                                                       const RepositoryFile &before,
                                                       const RepositoryFile &after);
/**
 * @brief Opens can write transport.
 * @param interface SocketCAN interface name.
 * @param log Log supplied by the caller.
 * @param before Original verified document or repository entry.
 * @param after Requested replacement document or repository entry.
 * @param node Controller node identifier.
 * @return The open can write transport result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::unique_ptr<CanTransport> open_can_write_transport(const std::string &interface,
                                                       const std::filesystem::path &log,
                                                       const RepositoryFile &before,
                                                       const RepositoryFile &after,
                                                       unsigned node = 2);
// Ordinary read transport remains strictly read/release only.
/**
 * @brief Opens can read transport.
 * @param interface SocketCAN interface name.
 * @param log Log supplied by the caller.
 * @return The open can read transport result.
 */
std::unique_ptr<CanTransport> open_can_read_transport(const std::string &interface,
                                                      const std::filesystem::path &log);
// Pipe-only read transport: the owning BGM process gates and sends requests.
// This implementation opens no CAN socket and acquires no interface lease.
/**
 * @brief Opens stdio read transport.
 * @param log Log supplied by the caller.
 * @return The open stdio read transport result.
 */
std::unique_ptr<CanTransport> open_stdio_read_transport(const std::filesystem::path &log);
} // namespace rnet
