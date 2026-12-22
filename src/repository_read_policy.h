/**
 * @file repository_read_policy.h
 * @brief Repository read policy operations.
 */
#pragma once
#include <cstddef>
#include <cstdint>

namespace rnet {
// Shared read/session-release capability. No parameter download, power,
// enumeration, joystick or actuator commands can pass this policy.
/**
 * @brief Reports whether a CAN frame belongs to the supported read-only exchange.
 * @param id Protocol, parameter or resource identifier.
 * @param data Input bytes or value data for the operation.
 * @param size Size of the input or requested range.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool repository_read_allowed(std::uint32_t id, const std::uint8_t *data, std::size_t size);
/**
 * @brief Returns the repository release allowed value.
 * @param id Protocol, parameter or resource identifier.
 * @param data Input bytes or value data for the operation.
 * @param size Size of the input or requested range.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool repository_release_allowed(std::uint32_t id, const std::uint8_t *data, std::size_t size);
} // namespace rnet
