/**
 * @file CanPid68Writer.h
 * @brief Writer restricted to the explicitly validated pid68 change.
 */
#pragma once
#include "../can_reader.h"
#include "../repository_target.h"
#include "CanRepositoryWriter.h"
#include "CanTransport.h"
#include "Pid68ProgramResult.h"
#include <atomic>
#include <functional>

namespace rnet {
/**
 * @brief Writer restricted to the explicitly validated PID68 change.
 */
class CanPid68Writer {
    /**
     * @brief Writer retained by this instance.
     */
    CanRepositoryWriter writer_;

  public:
    /**
     * @brief Constructs writer restricted to the explicitly validated pid68 change.
     * @param t Borrowed CAN transport; it must outlive this instance.
     * @param c C supplied by the caller.
     * @param node Controller node identifier.
     * @pre The borrowed transport and cancellation flag outlive this instance.
     */
    CanPid68Writer(CanTransport &t, const std::atomic<bool> &c, unsigned node = 2);
    /**
     * @brief Validates the allowed write, performs it and verifies controller readback.
     * @param before Original verified document or repository entry.
     * @param after Requested replacement document or repository entry.
     * @param backup Backup supplied by the caller.
     * @return The program result.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    Pid68ProgramResult
    program(const RepositoryFile &before, const RepositoryFile &after,
            const std::function<void(const RepositoryFile &, const RepositoryFile &)> &backup);
};
} // namespace rnet
