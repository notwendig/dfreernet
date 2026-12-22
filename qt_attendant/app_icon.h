/**
 * @file app_icon.h
 * @brief App icon operations.
 */
#pragma once
#include <QIcon>

namespace attendant {
// Same joystick mark as icons/dfreernet-attendant.svg, without a QtSvg dependency.
/**
 * @brief Returns the application icon value.
 * @return The application icon result.
 */
QIcon applicationIcon();
} // namespace attendant
