/**
 * @file InterfaceLease.h
 * @brief Exclusive process-level lease for a socketcan interface.
 */
#pragma once
#include "types.h"
#include <string>

namespace rnet::detail_can_socket {
/**
 * @brief Exclusive process-level lease for a SocketCAN interface.
 */
class InterfaceLease {
    /**
     * @brief Fd retained by this instance.
     */
    int fd_ = -1;

  public:
    /**
     * @brief Constructs exclusive process-level lease for a socketcan interface.
     * @param interface SocketCAN interface name.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    explicit InterfaceLease(const std::string &interface);
    /**
     * @brief Releases the resources owned by this interface lease instance.
     */
    ~InterfaceLease();
};
} // namespace rnet::detail_can_socket
