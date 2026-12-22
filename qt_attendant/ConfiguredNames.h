/**
 * @file ConfiguredNames.h
 * @brief Validated display names, axis availability and softkey configuration.
 */
#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QString>

namespace attendant {
/**
 * @brief Validated display names, axis availability and softkey configuration.
 */
class ConfiguredNames {
  public:
    /**
     * @brief Loads and validates the supplied configuration or document.
     * @param object Object identifier or borrowed Qt object.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool load(const QJsonObject &object);
    /**
     * @brief Returns mode for this configured names.
     * @param oneBased One based supplied by the caller.
     * @return The mode result.
     */
    QString mode(int oneBased) const;
    /**
     * @brief Returns profile for this configured names.
     * @param oneBased One based supplied by the caller.
     * @return The profile result.
     */
    QString profile(int oneBased) const;
    /**
     * @brief Returns axis for this configured names.
     * @param code Protocol code or raw value.
     * @return The axis result.
     */
    QString axis(unsigned code) const;
    /**
     * @brief Returns axis displays for this configured names.
     * @return The axis displays result.
     */
    QJsonObject axisDisplays() const;
    /**
     * @brief Returns availability for this configured names.
     * @return The availability result.
     */
    QJsonObject availability() const;
    /**
     * @brief Returns icon order for this configured names.
     * @return The icon order result.
     */
    QJsonObject iconOrder() const;
    /**
     * @brief Returns ics for this configured names.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool ics() const;
    /**
     * @brief Returns softkeys for this configured names.
     * @return The softkeys result.
     */
    QJsonObject softkeys() const;
    /**
     * @brief Returns loaded for this configured names.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool loaded() const;

  private:
    /**
     * @brief Modes retained by this instance.
     */
    QMap<int, QString> modes_, profiles_ /**< @brief Profiles value or retained state. */,
        axes_ /**< @brief Axes value or retained state. */;
    /**
     * @brief Displays retained by this instance.
     */
    QJsonObject displays_, availability_ /**< @brief Availability value or retained state. */,
        order_ /**< @brief Order value or retained state. */,
        softkeys_ /**< @brief Softkeys value or retained state. */;
    /**
     * @brief Loaded retained by this instance.
     */
    bool loaded_ = false, ics_ /**< @brief Ics value or retained state. */ = false;
};
} // namespace attendant
