/**
 * @file RepositoryAcquireRejected.h
 * @brief Refused ownership acquisition that must not release another client’s repository.
 */
#pragma once
#include "PopRejected.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <initializer_list>

namespace rnet {
/**
 * @brief Refused ownership acquisition that must not release another client’s repository.
 */
class RepositoryAcquireRejected : public PopRejected {
  public:
    /**
     * @brief Constructs refused ownership acquisition that must not release another client’s
     * repository.
     * @param object Object identifier or borrowed Qt object.
     * @param abort Abort supplied by the caller.
     */
    RepositoryAcquireRejected(unsigned object, std::uint32_t abort);
};
} // namespace rnet
