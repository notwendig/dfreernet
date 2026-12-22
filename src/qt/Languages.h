/**
 * @file Languages.h
 * @brief Runtime language selection and translator lifetime manager.
 */
#pragma once
#include <QObject>
#include <QString>
#include <QTranslator>
#include <stdexcept>

namespace rnet::qt {
/**
 * @brief Runtime language selection and translator lifetime manager.
 */
class Languages final : public QObject {
  public:
    /**
     * @brief Constructs runtime language selection and translator lifetime manager.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @throws UiError If input validation or the underlying operation fails.
     */
    explicit Languages(QObject *parent);
    /**
     * @brief Returns language for this languages.
     * @return The language result.
     */
    const QString &language() const;
    /**
     * @brief Updates language.
     * @param code Protocol code or raw value.
     * @param persist Persist supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void setLanguage(const QString &code, bool persist = false);
    /**
     * @brief Returns saved language for this languages.
     * @return The saved language result.
     */
    QString savedLanguage() const;

  private:
    /**
     * @brief Language retained by this instance.
     */
    QString language_;
    /**
     * @brief German retained by this instance.
     */
    QTranslator german_, qtGerman_ /**< @brief Qt german value or retained state. */;
};
} // namespace rnet::qt
