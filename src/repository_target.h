/**
 * @file repository_target.h
 * @brief Repository target operations.
 */
#pragma once

namespace rnet {
struct RepositoryTarget;
}

#include "can/CanFrame.h"
#include "can/CanRepositoryReader.h"
#include "can/CanResponseTimeout.h"
#include "can/CanTransport.h"
#include "can/PopRejected.h"
#include "can/RepositoryAcquireRejected.h"
#include "can_reader.h"
#include "document/RepositoryTarget.h"

namespace rnet {
// The two repository slots observed on the local system. Never infer a target
// from a filename, a failed request or the first available repository alone.
/**
 * @brief Returns the supported write node value.
 * @param node Controller node identifier.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool supported_write_node(unsigned node);

/**
 * @brief Finds repository target.
 * @param transport Borrowed CAN transport; it must outlive this instance.
 * @param cancelled Borrowed cancellation flag.
 * @param expected Expected supplied by the caller.
 * @param log Log supplied by the caller.
 * @return The find repository target result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
RepositoryTarget find_repository_target(CanTransport &transport, const std::atomic<bool> &cancelled,
                                        const std::vector<RepositoryFile> &expected,
                                        const std::function<void(const std::string &)> &log = {});
} // namespace rnet
