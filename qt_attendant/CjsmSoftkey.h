/**
 * @file CjsmSoftkey.h
 * @brief Short-press and hold-button gesture mapped to configured controller functions.
 */
#pragma once
#include <QPushButton>
#include <QTimer>

namespace attendant {
/**
 * @brief Short-press and hold-button gesture mapped to configured controller functions.
 */
class CjsmSoftkey final : public QPushButton {
    Q_OBJECT
  public:
    /**
     * @brief Constructs short-press and hold-button gesture mapped to configured controller
     * functions.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit CjsmSoftkey(QWidget *parent = nullptr);
    /**
     * @brief Applies the supplied configuration after validation.
     * @param first First supplied by the caller.
     * @param second Second supplied by the caller.
     * @param holdMs Hold ms supplied by the caller.
     * @param firstName First name supplied by the caller.
     * @param secondName Second name supplied by the caller.
     * @param right Right supplied by the caller.
     */
    void configure(int first, int second, int holdMs, const QString &firstName,
                   const QString &secondName, bool right);
    /**
     * @brief Reports whether gesture.
     */
    void cancelGesture();
    /**
     * @brief Updates hotkey hint.
     * @param hint Hint supplied by the caller.
     */
    void setHotkeyHint(const QString &hint);
    /**
     * @brief Begins key press.
     */
    void beginKeyPress();
    /**
     * @brief Ends key press.
     */
    void endKeyPress();
  signals:
    /**
     * @brief Performs function requested for cjsm softkey.
     * @param function Configured controller function code.
     */
    void functionRequested(int function);

  protected:
    /**
     * @brief Paints the widget using its current display state.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void paintEvent(QPaintEvent *event) override;
    /**
     * @brief Handles the Qt event while preserving the widget’s input barriers.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool event(QEvent *event) override;

  private:
    /**
     * @brief Hold retained by this instance.
     */
    QTimer hold_;
    /**
     * @brief Hint retained by this instance.
     */
    QString hint_;
    /**
     * @brief First retained by this instance.
     */
    int first_ = 255, second_ /**< @brief Second value or retained state. */ = 255,
        delay_ /**< @brief Delay value or retained state. */ = 1000;
    /**
     * @brief Right retained by this instance.
     */
    bool right_ = false, armed_ /**< @brief Armed value or retained state. */ = false,
         timed_ /**< @brief Timed value or retained state. */ = false;
};
} // namespace attendant
