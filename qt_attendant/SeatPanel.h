/**
 * @file SeatPanel.h
 * @brief Seat-function selection and hold-to-move controls.
 */
#pragma once
#include "SeatingNavigation.h"
#include "seating_selection.h"
#include <QElapsedTimer>
#include <QHash>
#include <QJsonObject>
#include <QKeySequence>
#include <QPointer>
#include <QSet>
#include <QTimer>
#include <QWidget>
#include <memory>

class QPushButton;

namespace Ui {
class SeatPanel;
}

namespace attendant {
/**
 * @brief Seat-function selection and hold-to-move controls.
 */
class SeatPanel final : public QWidget {
    Q_OBJECT
  public:
    /**
     * @brief Constructs seat-function selection and hold-to-move controls.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit SeatPanel(QWidget *parent = nullptr);
    /**
     * @brief Releases the resources owned by this seat panel instance.
     */
    ~SeatPanel() override;
    /**
     * @brief Updates input active.
     * @param active Active supplied by the caller.
     */
    void setInputActive(bool active);
    /**
     * @brief Updates cursor hotkeys.
     * @param keys Keys supplied by the caller.
     * @param enabled Enabled supplied by the caller.
     */
    void setCursorHotkeys(const QList<QKeySequence> &keys, bool enabled = true);
    /**
     * @brief Updates selection.
     * @param axis Confirmed or requested seating axis.
     * @param revision Revision supplied by the caller.
     * @param configuredName Configured name supplied by the caller.
     * @param picture Picture supplied by the caller.
     */
    void setSelection(SeatAxis axis, quint64 revision = 0, const QString &configuredName = {},
                      int picture = -1);
    /**
     * @brief Updates axis displays.
     * @param displays Displays supplied by the caller.
     */
    void setAxisDisplays(const QJsonObject &displays);
    /**
     * @brief Updates available axes.
     * @param available Available supplied by the caller.
     */
    void setAvailableAxes(const QJsonObject &available);
    /**
     * @brief Loads reference artwork.
     * @param directory Directory supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool loadReferenceArtwork(const QString &directory = {});
  signals:
    /**
     * @brief Performs input requested for seat panel.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void inputRequested(double x, double y);

  protected:
    /**
     * @brief Performs change event for seat panel.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;
    /**
     * @brief Filters events relevant to this component.
     * @param target Target supplied by the caller.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool eventFilter(QObject *target, QEvent *event) override;

  private:
    /**
     * @brief Ui retained by this instance.
     */
    std::unique_ptr<Ui::SeatPanel> ui_;
    /**
     * @brief Heartbeat retained by this instance.
     */
    QTimer heartbeat_;
    /**
     * @brief Clock retained by this instance.
     */
    QElapsedTimer clock_;
    /**
     * @brief Navigation retained by this instance.
     */
    SeatingNavigation navigation_;
    /**
     * @brief Revision retained by this instance.
     */
    quint64 revision_ = 0;
    /**
     * @brief Configured name retained by this instance.
     */
    QString configuredName_;
    /**
     * @brief Displays retained by this instance.
     */
    QJsonObject displays_, available_ /**< @brief Available value or retained state. */;
    /**
     * @brief Picture retained by this instance.
     */
    int picture_ = -1;
    /**
     * @brief Held button retained by this instance.
     */
    QPointer<QPushButton> heldButton_;
    /**
     * @brief Cursor button retained by this instance.
     */
    QPointer<QPushButton> cursorButton_;
    /**
     * @brief Cursor keys retained by this instance.
     */
    QSet<int> cursorKeys_;
    /**
     * @brief Cursor blocked retained by this instance.
     */
    bool cursorBlocked_ = false,
         hotkeysEnabled_ /**< @brief Hotkeys enabled value or retained state. */ = true;
    /**
     * @brief Cursor hotkeys retained by this instance.
     */
    QList<QKeySequence> cursorHotkeys_{QKeySequence(Qt::Key_Left), QKeySequence(Qt::Key_Right),
                                       QKeySequence(Qt::Key_Up), QKeySequence(Qt::Key_Down)};
    /**
     * @brief Cursor actions retained by this instance.
     */
    QHash<int, int> cursorActions_;
    /**
     * @brief Axis retained by this instance.
     */
    SeatAxis axis_ = SeatAxis::Unknown;
    /**
     * @brief Display axis retained by this instance.
     */
    SeatAxis displayAxis_ = SeatAxis::Unknown;
    /**
     * @brief Display picture retained by this instance.
     */
    int displayPicture_ = 0;
    /**
     * @brief Display name retained by this instance.
     */
    QString displayName_;
    /**
     * @brief Active retained by this instance.
     */
    bool active_ = false;
    /**
     * @brief X retained by this instance.
     */
    double x_ = 0, y_ /**< @brief Y value or retained state. */ = 0;
    /**
     * @brief Begins seat panel.
     * @param button Button supplied by the caller.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void begin(QPushButton *button, double x, double y);
    /**
     * @brief Reports whether input.
     */
    void cancelInput();
    /**
     * @brief Refreshes seat panel.
     */
    void refresh();
    /**
     * @brief Returns picture for this seat panel.
     * @return The picture result.
     */
    int picture() const;
};
} // namespace attendant
