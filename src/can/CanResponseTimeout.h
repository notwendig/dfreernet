/**
 * @file CanResponseTimeout.h
 * @brief Failure indicating that no matching can response arrived before its deadline.
 */
#pragma once
#include <atomic>
#include <functional>
#include <initializer_list>
#include <stdexcept>

namespace rnet {
/**
 * @brief Failure indicating that no matching CAN response arrived before its deadline.
 */
class CanResponseTimeout : public std::runtime_error {
  public:
    /**
     * @brief Constructs failure indicating that no matching can response arrived before its
     * deadline.
     */
    CanResponseTimeout();
};
} // namespace rnet
