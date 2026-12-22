/**
 * @file HotkeyButton.h
 * @brief Push button displaying an accessible keyboard shortcut hint.
 */
#pragma once
#include <QPushButton>

namespace attendant {
/**
 * @brief Push button displaying an accessible keyboard shortcut hint.
 */
class HotkeyButton final : public QPushButton {
  public:
    /**
     * @brief Constructs push button displaying an accessible keyboard shortcut hint.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit HotkeyButton(QWidget *parent = nullptr);
    /**
     * @brief Updates hotkey hint.
     * @param hint Hint supplied by the caller.
     */
    void setHotkeyHint(const QString &hint);

  protected:
    /**
     * @brief Handles the Qt event while preserving the widget’s input barriers.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool event(QEvent *event) override;
    /**
     * @brief Paints the widget using its current display state.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void paintEvent(QPaintEvent *event) override;

  private:
    /**
     * @brief Hint retained by this instance.
     */
    QString hint_;
};
} // namespace attendant
