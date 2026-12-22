/**
 * @file ble_protocol.h
 * @brief Ble protocol operations.
 */
#pragma once

namespace attendant::ble {
struct Command;

struct Status;

class Session;

class Reassembly;
} // namespace attendant::ble

#include <QByteArray>
#include <QString>
#include <optional>

namespace attendant::ble {
/**
 * @brief Service uuid shared by this implementation.
 */
inline constexpr auto serviceUuid = "32189cc0-67e2-4e1b-b743-13f88ba83000";
/**
 * @brief Challenge uuid shared by this implementation.
 */
inline constexpr auto challengeUuid = "32189cc0-67e2-4e1b-b743-13f88ba83001";
/**
 * @brief Authenticate uuid shared by this implementation.
 */
inline constexpr auto authenticateUuid = "32189cc0-67e2-4e1b-b743-13f88ba83002";
/**
 * @brief Command uuid shared by this implementation.
 */
inline constexpr auto commandUuid = "32189cc0-67e2-4e1b-b743-13f88ba83003";
/**
 * @brief Status uuid shared by this implementation.
 */
inline constexpr auto statusUuid = "32189cc0-67e2-4e1b-b743-13f88ba83004";
/**
 * @brief Names uuid shared by this implementation.
 */
inline constexpr auto namesUuid = "32189cc0-67e2-4e1b-b743-13f88ba83005";
/** @brief Supported states or choices for operation. */
enum class Operation : quint8 { /** @brief Take state or value. */ Take = 1,
                                /** @brief Return state or value. */ Return,
                                /** @brief Mode state or value. */ Mode,
                                /** @brief Speed state or value. */ Speed,
                                /** @brief Set speed state or value. */ SetSpeed,
                                /** @brief Pause state or value. */ Pause,
                                /** @brief Resume state or value. */ Resume,
                                /** @brief Axes state or value. */ Axes,
                                /** @brief Metadata state or value. */ Metadata };

/** @brief Supported states or choices for flag. */
enum Flag : quint8 { /** @brief Powered state or value. */ Powered = 1,
                     /** @brief Enabled state or value. */ Enabled = 2,
                     /** @brief Owned state or value. */ Owned = 4,
                     /** @brief Held state or value. */ Held = 8,
                     /** @brief Suspended state or value. */ Suspended = 16,
                     /** @brief Remote state or value. */ Remote = 32,
                     /** @brief Authenticated state or value. */ Authenticated = 64,
                     /** @brief Can resume state or value. */ CanResume = 128 };

} // namespace attendant::ble

#include "ble/Command.h"
#include "ble/Status.h"

namespace attendant::ble {
/**
 * @brief Encodes the current operation.
 * @param command Command supplied by the caller.
 * @return The encode result.
 */
QByteArray encode(const Command &command);
/**
 * @brief Encodes and authenticates a command with the established BLE wire format.
 * @param command Command supplied by the caller.
 * @param key Private authentication key; never logged.
 * @param challenge Session-specific authentication challenge.
 * @return The sign command result.
 */
QByteArray signCommand(const Command &command, const QByteArray &key, const QByteArray &challenge);
/**
 * @brief Decodes command.
 * @param data Input bytes or value data for the operation.
 * @return The decode command result.
 */
std::optional<Command> decodeCommand(const QByteArray &data);
/**
 * @brief Encodes the current operation.
 * @param command Command supplied by the caller.
 * @return The encode result.
 */
QByteArray encode(const Status &command);
/**
 * @brief Decodes status.
 * @param data Input bytes or value data for the operation.
 * @return The decode status result.
 */
std::optional<Status> decodeStatus(const QByteArray &data);
/**
 * @brief Computes the established client authentication proof for this session.
 * @param key Private authentication key; never logged.
 * @param challenge Session-specific authentication challenge.
 * @return The authentication tag result.
 */
QByteArray authenticationTag(const QByteArray &key, const QByteArray &challenge);
/**
 * @brief Computes the established server authentication proof for this session.
 * @param key Private authentication key; never logged.
 * @param challenge Session-specific authentication challenge.
 * @return The server authentication tag result.
 */
QByteArray serverAuthenticationTag(const QByteArray &key, const QByteArray &challenge);
/**
 * @brief Obtains fresh bytes from the platform random source.
 * @param count Number of bytes, elements or records.
 * @return The random bytes result.
 */
QByteArray randomBytes(int count);
/**
 * @brief Loads a private BLE key or creates and persists one for a new installation.
 * @param file Input or destination file.
 * @return The load or create key result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
QByteArray loadOrCreateKey(const QString &file);

/**
 * @brief Splits bounded metadata into ordered wire-format notification fragments.
 * @param data Input bytes or value data for the operation.
 * @param message User-facing error text or fragment message identifier.
 * @return The fragments result.
 */
QList<QByteArray> fragments(const QByteArray &data, quint16 message);

} // namespace attendant::ble
