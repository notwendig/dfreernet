/**
 * @file Bus.h
 * @brief Test can peer implementing repository ownership and readback behavior.
 */
#pragma once
#include "types.h"
#include <atomic>
#include <deque>
#include <vector>

namespace detail_repository_target_test {
/**
 * @brief Test CAN peer implementing repository ownership and readback behavior.
 */
struct Bus final : CanTransport {
    /**
     * @brief Two retained by this instance.
     */
    Peer two, three /**< @brief Three value or retained state. */;
    /**
     * @brief Present two retained by this instance.
     */
    bool presentTwo = false,
         presentThree /**< @brief Present three value or retained state. */ = false,
         readOnly /**< @brief Read only value or retained state. */ = true,
         silentTwo /**< @brief Silent two value or retained state. */ = false,
         failTransfer /**< @brief Fail transfer value or retained state. */ = false;
    /**
     * @brief Status abort retained by this instance.
     */
    unsigned statusAbort = 0x20;
    /**
     * @brief Active retained by this instance.
     */
    Peer *active = nullptr;
    /**
     * @brief Replies retained by this instance.
     */
    std::deque<CanFrame> replies;
    /**
     * @brief Requests retained by this instance.
     */
    std::vector<CanFrame> requests;
    /**
     * @brief Constructs test can peer implementing repository ownership and readback behavior.
     * @param before Original verified document or repository entry.
     * @param after Requested replacement document or repository entry.
     * @param cancel Borrowed cancellation flag; it must outlive the operation.
     */
    Bus(const RepositoryFile &before, const RepositoryFile &after, std::atomic<bool> &cancel);
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     * @throws CanResponseTimeout If input validation or the underlying operation fails.
     */
    void send(const CanFrame &frame) override;
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param frame CAN identifier and payload to process.
     * @param timeout Timeout supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool receive(CanFrame &frame, unsigned timeout) override;
};
} // namespace detail_repository_target_test
