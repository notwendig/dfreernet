/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "Frame.h"
#include "types.h"
/**
 * @brief Returns the frames value.
 * @param path Input or destination filesystem path.
 * @return The frames result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::vector<Frame> frames(const std::filesystem::path &path);
/**
 * @brief Performs rejects for the current operation.
 * @param operation Operation supplied by the caller.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void rejects(const std::function<void()> &operation);
/**
 * @brief Checks payload.
 * @param bytes Serialized input bytes; the caller retains ownership.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void check_payload(const rnet::Bytes &bytes);
