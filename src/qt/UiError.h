/**
 * @file UiError.h
 * @brief User-facing translated error with a stable source message.
 */
#pragma once
#include <QObject>
#include <QString>
#include <QTranslator>
#include <stdexcept>
#include <string>

namespace rnet::qt {
/**
 * @brief User-facing translated error with a stable source message.
 */
class UiError : public std::runtime_error {
  public:
    /**
     * @brief Constructs user-facing translated error with a stable source message.
     * @param message User-facing error text or fragment message identifier.
     */
    explicit UiError(const QString &message);
    /**
     * @brief Constructs user-facing translated error with a stable source message.
     * @param message User-facing error text or fragment message identifier.
     */
    explicit UiError(const std::string &message);
    /**
     * @brief Constructs user-facing translated error with a stable source message.
     * @param message User-facing error text or fragment message identifier.
     */
    explicit UiError(const char *message);
};
} // namespace rnet::qt
