/**
 * @file CanViewControls.h
 * @brief Controls for following can traffic and selecting count or frequency display.
 */
#pragma once
#include "CanFrameTable.h"
#include <QElapsedTimer>
#include <QTableWidget>
#include <QTimer>
#include <QToolButton>
#include <functional>
#include <map>

namespace rnet::qt {
/**
 * @brief Controls for following CAN traffic and selecting count or frequency display.
 */
class CanViewControls final : public QWidget {
  public:
    /**
     * @brief Constructs controls for following can traffic and selecting count or frequency
     * display.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @param name Display, object or resource name.
     * @param settingsPrefix Settings prefix supplied by the caller.
     * @param defaultFollow Default follow supplied by the caller.
     * @param changed Changed supplied by the caller.
     */
    CanViewControls(QWidget *parent, const char *name, const QString &settingsPrefix,
                    bool defaultFollow, std::function<void()> changed);
    /**
     * @brief Returns follow for this can view controls.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool follow() const;
    /**
     * @brief Returns average unit for this can view controls.
     * @return The average unit result.
     */
    CanFrameTable::AverageUnit averageUnit() const;
    /**
     * @brief Updates translated labels for can view controls.
     */
    void retranslate();

  private:
    /**
     * @brief Follow retained by this instance.
     */
    QToolButton *follow_ = nullptr;
    /**
     * @brief Count retained by this instance.
     */
    QToolButton *count_ = nullptr;
    /**
     * @brief Hertz retained by this instance.
     */
    QToolButton *hertz_ = nullptr;
    /**
     * @brief Milliseconds retained by this instance.
     */
    QToolButton *milliseconds_ = nullptr;
};
} // namespace rnet::qt
