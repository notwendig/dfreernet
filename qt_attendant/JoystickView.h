/**
 * @file JoystickView.h
 * @brief Circular joystick input view with focus and outside-press barriers.
 */
#pragma once
#include <QElapsedTimer>
#include <QGraphicsView>
#include <QHash>
#include <QKeySequence>
#include <QTimer>

class QGraphicsEllipseItem;

namespace attendant {
/**
 * @brief Circular joystick input view with focus and outside-press barriers.
 */
class JoystickView final : public QGraphicsView {
    Q_OBJECT
  public:
    /**
     * @brief Constructs circular joystick input view with focus and outside-press barriers.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit JoystickView(QWidget *parent = nullptr);
    /**
     * @brief Updates input active.
     * @param active Active supplied by the caller.
     */
    void setInputActive(bool active);
    /**
     * @brief Updates display axes.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void setDisplayAxes(double x, double y);
    /**
     * @brief Updates dark theme.
     * @param dark Dark supplied by the caller.
     */
    void setDarkTheme(bool dark);
    /**
     * @brief Updates cursor hotkeys.
     * @param keys Keys supplied by the caller.
     * @param enabled Enabled supplied by the caller.
     */
    void setCursorHotkeys(const QList<QKeySequence> &keys, bool enabled = true);
  signals:
    /**
     * @brief Performs input requested for joystick view.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void inputRequested(double x, double y);

  protected:
    /**
     * @brief Filters events relevant to this component.
     * @param target Target supplied by the caller.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool eventFilter(QObject *target, QEvent *event) override;
    /**
     * @brief Updates the view geometry after a widget resize.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void resizeEvent(QResizeEvent *event) override;
    /**
     * @brief Performs change event for joystick view.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;
    /**
     * @brief Returns the viewport event value.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool viewportEvent(QEvent *event) override;
    /**
     * @brief Processes a pointer press inside the permitted input area.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void mousePressEvent(QMouseEvent *event) override;
    /**
     * @brief Processes pointer movement for an active gesture.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void mouseMoveEvent(QMouseEvent *event) override;
    /**
     * @brief Ends the pointer gesture and clears held input.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void mouseReleaseEvent(QMouseEvent *event) override;

  private:
    /**
     * @brief Disk retained by this instance.
     */
    QGraphicsEllipseItem *disk_, *knob_ /**< @brief Knob value or retained state. */;
    /**
     * @brief Heartbeat retained by this instance.
     */
    QTimer heartbeat_;
    /**
     * @brief Input active retained by this instance.
     */
    bool inputActive_ = false, armed_ /**< @brief Armed value or retained state. */ = false,
         dark_ /**< @brief Dark value or retained state. */ = false;
    /**
     * @brief Touch id retained by this instance.
     */
    int touchId_ = -1;
    /**
     * @brief Axes retained by this instance.
     */
    QPointF axes_;
    /**
     * @brief Cursor hotkeys retained by this instance.
     */
    QList<QKeySequence> cursorHotkeys_;
    /**
     * @brief Cursor actions retained by this instance.
     */
    QHash<int, int> cursorActions_;
    /**
     * @brief Cursor starts retained by this instance.
     */
    QHash<int, qint64> cursorStarts_;
    /**
     * @brief Clock retained by this instance.
     */
    QElapsedTimer clock_;
    /**
     * @brief Hotkeys enabled retained by this instance.
     */
    bool hotkeysEnabled_ = true,
         cursorBlocked_ /**< @brief Cursor blocked value or retained state. */ = false;
    /**
     * @brief Updates input.
     * @param viewportPosition Viewport position supplied by the caller.
     */
    void updateInput(const QPointF &viewportPosition);
    /**
     * @brief Updates cursor input.
     */
    void updateCursorInput();
    /**
     * @brief Reports whether input.
     */
    void cancelInput();
    /**
     * @brief Refreshes colors.
     */
    void refreshColors();
};
} // namespace attendant
