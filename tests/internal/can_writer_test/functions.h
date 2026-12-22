/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "Peer.h"
#include "types.h"

namespace detail_can_writer_test {
/**
 * @brief Checks the current operation.
 * @param ok Ok supplied by the caller.
 * @param text Input or display text.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void check(bool ok, const char *text);
} // namespace detail_can_writer_test

namespace detail_can_writer_test {
/**
 * @brief Reads the next little-endian 32-bit value.
 * @param b Input byte buffer or primitive value.
 * @return The u32 result.
 */
std::uint32_t u32(const Bytes &b);
} // namespace detail_can_writer_test

namespace detail_can_writer_test {
/**
 * @brief Returns the file crc value.
 * @param f F supplied by the caller.
 * @return The file crc result.
 */
std::uint16_t fileCrc(const RepositoryFile &f);
} // namespace detail_can_writer_test

namespace detail_can_writer_test {
/**
 * @brief Performs fix common for the current operation.
 * @param b Input byte buffer or primitive value.
 */
void fixCommon(Bytes &b);
} // namespace detail_can_writer_test
