/**
 * @file can_writer.h
 * @brief Can writer operations.
 */
#pragma once

namespace rnet {
class ControllerReadbackError;

struct Pid68ProgramResult;

class CanRepositoryWriter;

class CanPid68Writer;
} // namespace rnet

#include "can/CanFrame.h"
#include "can/CanRepositoryReader.h"
#include "can/CanResponseTimeout.h"
#include "can/CanTransport.h"
#include "can/PopRejected.h"
#include "can/RepositoryAcquireRejected.h"
#include "can_reader.h"
#include "document/RepositoryTarget.h"
#include "repository_target.h"

namespace rnet {
// Deliberately limited to the verified PID68 mapping (file 10006/v22, 623
// bytes). Compatibility validation for the original PID68-only helper.
/**
 * @brief Rejects any PID68 modification outside the explicitly supported change.
 * @param before Original verified document or repository entry.
 * @param after Requested replacement document or repository entry.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void validate_pid68_change(const RepositoryFile &before, const RepositoryFile &after);

/**
 * @brief Validates repository change.
 * @param before Original verified document or repository entry.
 * @param after Requested replacement document or repository entry.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void validate_repository_change(const RepositoryFile &before, const RepositoryFile &after);

} // namespace rnet
