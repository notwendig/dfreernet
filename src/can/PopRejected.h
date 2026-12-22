/**
 * @file PopRejected.h
 * @brief Controller rejection carrying the pop object identifier and abort code.
 */
#pragma once
#include <atomic>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <stdexcept>

namespace rnet {
/**
 * @brief Controller rejection carrying the POP object identifier and abort code.
 */
class PopRejected : public std::runtime_error {
  public:
    /**
     * @brief Odi retained by this instance.
     */
    unsigned odi;
    /**
     * @brief Code retained by this instance.
     */
    std::uint32_t code;
    /**
     * @brief Constructs controller rejection carrying the pop object identifier and abort code.
     * @param object Object identifier or borrowed Qt object.
     * @param abort Abort supplied by the caller.
     */
    PopRejected(unsigned object, std::uint32_t abort);
};
} // namespace rnet
