/**
 * @file controller_write_result.h
 * @brief Controller write result operations.
 */
#pragma once
#include <QRegularExpression>

namespace rnet::qt {
/**
 * @brief Checks target, release and completion markers in their required order.
 * @param output Operation output or destination path.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool verified_controller_write(const QString &output);
} // namespace rnet::qt
