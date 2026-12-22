/**
 * @file i18n.h
 * @brief I18n operations.
 */
#pragma once

namespace rnet::qt {
class UiError;

class Languages;
} // namespace rnet::qt

#include "Languages.h"
#include <QObject>
#include <QString>
#include <QTranslator>
#include <stdexcept>

namespace rnet::qt {

/**
 * @brief Returns the languages value.
 * @return The languages result.
 */
Languages &languages();
/**
 * @brief Returns the localized error value.
 * @param message User-facing error text or fragment message identifier.
 * @return The localized error result.
 */
QString localizedError(const char *message);
} // namespace rnet::qt
