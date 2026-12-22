/**
 * @file app_settings.h
 * @brief App settings operations.
 */
#pragma once

namespace rnet::qt {
struct AppSettings;
}

#include <QString>
class QScreen;

namespace rnet::qt {

/**
 * @brief Returns the preferred screen value.
 * @return The preferred screen result.
 */
QScreen *preferredScreen();
/**
 * @brief Applies app font.
 * @param points Points supplied by the caller.
 */
void applyAppFont(int points);
} // namespace rnet::qt
