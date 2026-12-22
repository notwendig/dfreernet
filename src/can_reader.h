/**
 * @file can_reader.h
 * @brief Can reader operations.
 */
#pragma once

namespace rnet {
struct CanFrame;

class CanTransport;

class CanResponseTimeout;

class PopRejected;

class RepositoryAcquireRejected;

class CanRepositoryReader;
} // namespace rnet

#include "can/CanFrame.h"
#include "document/RepositoryFile.h"
#include "document/RepositoryLayout.h"
#include "document/RepositorySection.h"
#include "document/RnetDocument.h"
#include <atomic>
#include <functional>
#include <initializer_list>

namespace rnet {

// Match a reply addressed to programmer F, never a same-object request
// between controller modules or a reply belonging to another client.
/**
 * @brief Matches a reply addressed to this programmer, excluding other clients and requests.
 * @param frame CAN identifier and payload to process.
 * @param node Controller node identifier.
 * @param odi POP object dictionary index.
 * @param codes Codes supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool repository_reply(const CanFrame &frame, unsigned node, std::uint8_t odi,
                      std::initializer_list<std::uint8_t> codes);

// Explicit refusal of the initial ownership request. The reader acquired
// nothing and must not release another client's ownership in this case.

// Bounded read-only implementation of the observed 78F/790 and 1E42/1E43
// exchange. The plan contains selectors only, never response bytes or sizes.

/**
 * @brief Reads can plan.
 * @param path Input or destination filesystem path.
 * @return The read can plan result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::vector<std::uint32_t> read_can_plan(const std::filesystem::path &path);
} // namespace rnet
