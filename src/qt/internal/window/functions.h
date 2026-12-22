/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "ChangedValueDelegate.h"
#include "types.h"

namespace rnet::qt::detail_window {
/**
 * @brief Returns the power module trip description value.
 * @param code Protocol code or raw value.
 * @return The power module trip description result.
 */
QString powerModuleTripDescription(unsigned code);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the access color value.
 * @param level Level supplied by the caller.
 * @return The access color result.
 */
QColor accessColor(int level);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the path value.
 * @param s S supplied by the caller.
 * @return The path result.
 */
std::filesystem::path path(const QString &s);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the hex value.
 * @param n Number of bytes or elements.
 * @return The hex result.
 */
QString hex(unsigned n);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the array value.
 * @param b Input byte buffer or primitive value.
 * @return The array result.
 */
QByteArray array(const Bytes &b);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Performs write new for the current operation.
 * @param name Display, object or resource name.
 * @param b Input byte buffer or primitive value.
 * @throws UiError If input validation or the underlying operation fails.
 */
void writeNew(const QString &name, const Bytes &b);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the csv value.
 * @param s S supplied by the caller.
 * @return The csv result.
 */
QString csv(QString s);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the implemented value.
 * @param id Protocol, parameter or resource identifier.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool implemented(unsigned id);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Reports whether system test command.
 * @param id Protocol, parameter or resource identifier.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool isSystemTestCommand(unsigned id);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Returns the system test frame value.
 * @param command Command supplied by the caller.
 * @param id Protocol, parameter or resource identifier.
 * @param extended Extended supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool systemTestFrame(unsigned command, unsigned id, bool extended);
} // namespace rnet::qt::detail_window

namespace rnet::qt::detail_window {
/**
 * @brief Performs fill metadata for the current operation.
 * @param row Zero-based model row.
 * @param parameter Parameter supplied by the caller.
 * @param numeric Numeric supplied by the caller.
 */
void fillMetadata(Row &row, const ParameterDefinition &parameter, bool numeric);
} // namespace rnet::qt::detail_window
