/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "Database.h"
#include "types.h"

namespace rnet::detail_runtime_resources {
/**
 * @brief Returns the inflate value.
 * @param packed Packed supplied by the caller.
 * @return The inflate result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
Bytes inflate(const Bytes &packed);
} // namespace rnet::detail_runtime_resources

namespace rnet::detail_runtime_resources {
/**
 * @brief Performs ensure core application for the current operation.
 */
void ensureCoreApplication();
} // namespace rnet::detail_runtime_resources

namespace rnet::detail_runtime_resources {
/**
 * @brief Returns the database path value.
 * @return The database path result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
QString databasePath();
} // namespace rnet::detail_runtime_resources

namespace rnet::detail_runtime_resources {
/**
 * @brief Returns the blob value.
 * @param name Display, object or resource name.
 * @return The blob result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
Bytes blob(const char *name);
} // namespace rnet::detail_runtime_resources

namespace rnet::detail_runtime_resources {
/**
 * @brief Returns the text value.
 * @param v Value to encode or apply.
 * @return The text result.
 */
std::u16string text(const QVariant &v);
} // namespace rnet::detail_runtime_resources

namespace rnet::detail_runtime_resources {
/**
 * @brief Loads catalog.
 * @param path Input or destination filesystem path.
 * @return The load catalog result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
ParameterCatalog loadCatalog(const QString &path = {});
} // namespace rnet::detail_runtime_resources
