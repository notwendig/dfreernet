/**
 * @file ReadbackRacePeer.h
 * @brief Controller fixture that changes data during write verification.
 */
#pragma once
#include "types.h"
#include <atomic>

namespace detail_repository_target_test {
/**
 * @brief Controller fixture that changes data during write verification.
 */
struct ReadbackRacePeer final : Peer {
    /**
     * @brief Denial retained by this instance.
     */
    unsigned denial = 0x26, foreignPolls /**< @brief Foreign polls value or retained state. */ = 0,
             acquireAttempts /**< @brief Acquire attempts value or retained state. */ = 0,
             foreignReleases /**< @brief Foreign releases value or retained state. */ = 0;
    /**
     * @brief Raced retained by this instance.
     */
    bool raced = false,
         lateReleaseDenial /**< @brief Late release denial value or retained state. */ = false;
    /**
     * @brief Constructs controller fixture that changes data during write verification.
     * @param before Original verified document or repository entry.
     * @param after Requested replacement document or repository entry.
     * @param cancel Borrowed cancellation flag; it must outlive the operation.
     */
    ReadbackRacePeer(const RepositoryFile &before, const RepositoryFile &after,
                     std::atomic<bool> &cancel);
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     */
    void send(const CanFrame &frame) override;
};
} // namespace detail_repository_target_test
