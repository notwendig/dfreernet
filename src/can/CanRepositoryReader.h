/**
 * @file CanRepositoryReader.h
 * @brief Bounded reader for the observed repository transfer protocol.
 */
#pragma once
#include "../document/RepositoryFile.h"
#include "CanFrame.h"
#include "CanTransport.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <initializer_list>

namespace rnet {
/**
 * @brief Bounded reader for the observed repository transfer protocol.
 */
class CanRepositoryReader {
    friend class CanPid68Writer;
    friend class CanRepositoryWriter;
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    CanTransport &transport_;
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    const std::atomic<bool> &cancelled_;
    /**
     * @brief Node retained by this instance.
     */
    unsigned node_ = 0;
    /**
     * @brief Reads the selected repository entry, optionally retaining ownership for verification.
     * @param selector Repository selector to request.
     * @param retainOwnership Retain ownership supplied by the caller.
     * @return The read impl result.
     * @throws PopRejected If input validation or the underlying operation fails.
     * @throws RepositoryAcquireRejected If input validation or the underlying operation fails.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    RepositoryFile read_impl(std::uint32_t selector, bool retainOwnership);
    /**
     * @brief Releases owned transfer state without throwing during error handling.
     * @param transfer Transfer supplied by the caller.
     */
    void cleanup(bool transfer) noexcept;
    /**
     * @brief Sends the validated frame through this transport.
     * @param tc Tc supplied by the caller.
     * @param odi POP object dictionary index.
     * @param value Value to read, display or apply.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    void send(std::uint8_t tc, std::uint8_t odi, std::uint32_t value = 0);
    /**
     * @brief Performs a bounded expedited POP exchange and returns its response value.
     * @param tc Tc supplied by the caller.
     * @param odi POP object dictionary index.
     * @param value Value to read, display or apply.
     * @return The quick result.
     * @throws PopRejected If input validation or the underlying operation fails.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    std::uint32_t quick(std::uint8_t tc, std::uint8_t odi, std::uint32_t value = 0);
    /**
     * @brief Waits for can repository reader.
     * @param matches Matches supplied by the caller.
     * @param timeout_ms Maximum time to wait, in milliseconds.
     * @return The wait result.
     * @throws CanResponseTimeout If input validation or the underlying operation fails.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    CanFrame wait(const std::function<bool(const CanFrame &)> &matches, unsigned timeout_ms = 3000);

  public:
    /**
     * @brief Constructs bounded reader for the observed repository transfer protocol.
     * @param t Borrowed CAN transport; it must outlive this instance.
     * @param cancel Borrowed cancellation flag; it must outlive the operation.
     * @param node Controller node identifier.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     * @pre The borrowed transport and cancellation flag outlive this instance.
     */
    CanRepositoryReader(CanTransport &t, const std::atomic<bool> &cancel, unsigned node = 0);
    /**
     * @brief Verifies the expected controller repository protocol before transfer.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void detect();
    /**
     * @brief Requests the current repository ownership status.
     * @return The repository status result.
     */
    std::uint32_t repository_status();
    /**
     * @brief Reads can repository reader.
     * @param selector Repository selector to request.
     * @return The read result.
     */
    RepositoryFile read(std::uint32_t selector);
};
} // namespace rnet
