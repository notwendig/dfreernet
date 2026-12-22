/**
 * @file CanRepositoryWriter.h
 * @brief Writer that validates an allowed change plan and verifies controller readback.
 */
#pragma once
#include "../can_reader.h"
#include "../repository_target.h"
#include "CanTransport.h"
#include "Pid68ProgramResult.h"
#include <atomic>
#include <functional>

namespace rnet {
/**
 * @brief Writer that validates an allowed change plan and verifies controller readback.
 */
class CanRepositoryWriter {
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    CanTransport &transport_;
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    const std::atomic<bool> &cancelled_;
    /**
     * @brief Node retained by this instance.
     */
    unsigned node_;
    /**
     * @brief Performs release for can repository writer.
     */
    void release() noexcept;

  public:
    /**
     * @brief Constructs writer that validates an allowed change plan and verifies controller
     * readback.
     * @param transport Borrowed CAN transport; it must outlive this instance.
     * @param cancelled Borrowed cancellation flag.
     * @param node Controller node identifier.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     * @pre The borrowed transport and cancellation flag outlive this instance.
     */
    CanRepositoryWriter(CanTransport &transport, const std::atomic<bool> &cancelled,
                        unsigned node = 2);
    // Backup callback must persist the entire prepared document before download.
    /**
     * @brief Validates the allowed write, performs it and verifies controller readback.
     * @param expectedBefore Expected before supplied by the caller.
     * @param after Requested replacement document or repository entry.
     * @param backup Backup supplied by the caller.
     * @return The program result.
     * @throws ControllerReadbackError If input validation or the underlying operation fails.
     * @throws PopRejected If input validation or the underlying operation fails.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    Pid68ProgramResult
    program(const RepositoryFile &expectedBefore, const RepositoryFile &after,
            const std::function<void(const RepositoryFile &, const RepositoryFile &)> &backup);
};
} // namespace rnet
