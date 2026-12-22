/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "FakeTransport.h"
#include "Result.h"
#include "types.h"

namespace detail_config_probe_test {
/**
 * @brief Returns the run value.
 * @param directory Directory supplied by the caller.
 * @param selected Selected entry or mode.
 * @param mode Requested controller or display mode.
 * @return The run result.
 */
Result run(const std::filesystem::path &directory, Scenario selected, const std::string &mode);
} // namespace detail_config_probe_test

namespace detail_config_probe_test {
/**
 * @brief Performs require for the current operation.
 * @param condition Condition supplied by the caller.
 * @param message User-facing error text or fragment message identifier.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void require(bool condition, const char *message);
} // namespace detail_config_probe_test
