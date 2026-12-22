/**
 * @file UiError.cpp
 * @brief User-facing translated error with a stable source message.
 */
#include "UiError.h"
#include "i18n.h"

namespace rnet::qt {
UiError::UiError(const QString &message) : std::runtime_error(message.toStdString()) {}

UiError::UiError(const std::string &message) : std::runtime_error(message) {}

UiError::UiError(const char *message) : std::runtime_error(message) {}
} // namespace rnet::qt
