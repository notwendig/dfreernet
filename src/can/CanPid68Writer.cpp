/**
 * @file CanPid68Writer.cpp
 * @brief Writer restricted to the explicitly validated pid68 change.
 */
#include "CanPid68Writer.h"
#include "../can_writer.h"
#include "../document/RepositoryTarget.h"
#include "CanFrame.h"
#include "CanRepositoryReader.h"
#include "CanResponseTimeout.h"
#include "PopRejected.h"
#include "RepositoryAcquireRejected.h"

namespace rnet {
CanPid68Writer::CanPid68Writer(CanTransport &t, const std::atomic<bool> &c, unsigned node)
    : writer_(t, c, node) {}

Pid68ProgramResult CanPid68Writer::program(
    const RepositoryFile &before, const RepositoryFile &after,
    const std::function<void(const RepositoryFile &, const RepositoryFile &)> &backup) {
    validate_pid68_change(before, after);
    return writer_.program(before, after, backup);
}
} // namespace rnet
