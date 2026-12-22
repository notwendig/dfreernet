/**
 * @file TrayController.h
 * @brief System-tray lifecycle and confirmed bgm return during window closure.
 */
#pragma once
#include <QMenu>
#include <QObject>
#include <QPointer>
#include <QSystemTrayIcon>
#include <QTimer>
#include <functional>

class QWidget;
class QSettings;

namespace attendant {
class AttendantController;

/**
 * @brief System-tray lifecycle and confirmed BGM return during window closure.
 */
class TrayController final : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Local aggregate holding options.
     */
    struct Options { /**
                      * @brief Start hidden retained by this instance.
                      */
        bool startHidden = false,
             minimizeToTray /**< @brief Minimize to tray value or retained state. */ = false,
             disabled /**< @brief Disabled value or retained state. */ = false;
    };

    /**
     * @brief Constructs system-tray lifecycle and confirmed bgm return during window closure.
     * @param window Window supplied by the caller.
     * @param controller Controller supplied by the caller.
     * @param settings Settings supplied by the caller.
     * @param options Options supplied by the caller.
     * @param available Available supplied by the caller.
     */
    TrayController(QWidget *window, AttendantController *controller, QSettings &settings,
                   Options options,
                   std::function<bool()> available = QSystemTrayIcon::isSystemTrayAvailable);
    /**
     * @brief Reports whether the required registration, link and controller state are fresh.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool available() const;
    /**
     * @brief Returns start hidden for this tray controller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool startHidden() const;
    /**
     * @brief Returns minimize to tray for this tray controller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool minimizeToTray() const;
    /**
     * @brief Returns the menu value.
     * @return The menu result.
     */
    QMenu *menu();
    /**
     * @brief Displays window.
     */
    void showWindow();
    /**
     * @brief Performs hide window for tray controller.
     */
    void hideWindow();
    /**
     * @brief Requests quit.
     */
    void requestQuit();
    /**
     * @brief Updates translated labels for tray controller.
     */
    void retranslate();
    /**
     * @brief Checks availability.
     */
    void checkAvailability();

  protected:
    /**
     * @brief Filters events relevant to this component.
     * @param object Object identifier or borrowed Qt object.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool eventFilter(QObject *object, QEvent *event) override;
  signals:
    /**
     * @brief Performs quit ready for tray controller.
     */
    void quitReady();

  private:
    /**
     * @brief Window retained by this instance.
     */
    QPointer<QWidget> window_;
    /**
     * @brief Controller retained by this instance.
     */
    AttendantController *controller_;
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    QSettings &settings_;
    /**
     * @brief Probe retained by this instance.
     */
    std::function<bool()> probe_;
    /**
     * @brief Available retained by this instance.
     */
    bool available_ = false,
         startHidden_ /**< @brief Start hidden value or retained state. */ = false,
         minimizeToTray_ /**< @brief Minimize to tray value or retained state. */ = false;
    /**
     * @brief Quitting retained by this instance.
     */
    bool quitting_ = false,
         hideAfterSuspend_ /**< @brief Hide after suspend value or retained state. */ = false,
         startHiddenPending_ /**< @brief Start hidden pending value or retained state. */ = false;
    /**
     * @brief Menu retained by this instance.
     */
    QMenu menu_;
    /**
     * @brief Icon retained by this instance.
     */
    QSystemTrayIcon icon_;
    /**
     * @brief Show retained by this instance.
     */
    QAction *show_, *hide_ /**< @brief Hide value or retained state. */,
        *suspend_ /**< @brief Suspend value or retained state. */,
        *start_ /**< @brief Start value or retained state. */,
        *minimize_ /**< @brief Minimize value or retained state. */,
        *quit_ /**< @brief Quit value or retained state. */;
    /**
     * @brief Availability timer retained by this instance.
     */
    QTimer availabilityTimer_;
    /**
     * @brief Suspend hide timer retained by this instance.
     */
    QTimer suspendHideTimer_;
    /**
     * @brief Refreshes tray controller.
     */
    void refresh();
};
} // namespace attendant
