/**
 * @file AttendantWindow.h
 * @brief Bgm window presenting input, configuration and confirmed controller state.
 */
#pragma once
#include <QHash>
#include <QKeySequence>
#include <QTimer>
#include <QWidget>
#include <memory>

/** @brief Project interfaces for Ui. */
namespace Ui {
class AttendantWindow;
}

namespace attendant {
class AttendantController;

class SeatScene3D;

/**
 * @brief BGM window presenting input, configuration and confirmed controller state.
 */
class AttendantWindow final : public QWidget {
    Q_OBJECT
  public:
    /**
     * @brief Constructs bgm window presenting input, configuration and confirmed controller state.
     * @param controller Controller supplied by the caller.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit AttendantWindow(AttendantController *controller, QWidget *parent = nullptr);
    /**
     * @brief Releases the resources owned by this attendant window instance.
     */
    ~AttendantWindow() override;
    /**
     * @brief Performs sync application active for attendant window.
     */
    void syncApplicationActive();
    /**
     * @brief Updates ble status.
     * @param status Status supplied by the caller.
     * @param error Error supplied by the caller.
     */
    void setBleStatus(const QString &status, bool error = false);
    /**
     * @brief Performs capture screenshot for attendant window.
     * @param path Input or destination filesystem path.
     */
    void captureScreenshot(const QString &path);
  signals:
    /**
     * @brief Performs screenshot saved for attendant window.
     * @param success Success supplied by the caller.
     */
    void screenshotSaved(bool success);

  protected:
    /**
     * @brief Handles the Qt event while preserving the widget’s input barriers.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool event(QEvent *event) override;
    /**
     * @brief Filters events relevant to this component.
     * @param object Object identifier or borrowed Qt object.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool eventFilter(QObject *object, QEvent *event) override;
    /**
     * @brief Handles window closure and any required control-return barrier.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void closeEvent(QCloseEvent *event) override;

  private:
    /**
     * @brief Ui retained by this instance.
     */
    std::unique_ptr<Ui::AttendantWindow> ui_;
    /**
     * @brief Controller retained by this instance.
     */
    AttendantController *controller_;
    /**
     * @brief Input active retained by this instance.
     */
    bool inputActive_ = false,
         refreshing_ /**< @brief Refreshing value or retained state. */ = false;
    /**
     * @brief Softkey notice retained by this instance.
     */
    QString softkeyNotice_;
    /**
     * @brief Notice timer retained by this instance.
     */
    QTimer noticeTimer_;
    /**
     * @brief Softkey mode retained by this instance.
     */
    int softkeyMode_ = -1;
    /**
     * @brief Compact retained by this instance.
     */
    bool compact_ = true,
         showSoftkeys_ /**< @brief Show softkeys value or retained state. */ = true,
         diagnostics_ /**< @brief Diagnostics value or retained state. */ = false,
         hotkeysEnabled_ /**< @brief Hotkeys enabled value or retained state. */ = true,
         geometryReady_ /**< @brief Geometry ready value or retained state. */ = false;
    /**
     * @brief Hotkeys retained by this instance.
     */
    QList<QKeySequence> hotkeys_;
    /**
     * @brief Seat labels retained by this instance.
     */
    QHash<unsigned, QString> seatLabels_;
    /**
     * @brief Held hotkeys retained by this instance.
     */
    QHash<int, int> heldHotkeys_;
    /**
     * @brief Geometry timer retained by this instance.
     */
    QTimer geometryTimer_;
    /**
     * @brief Gui scene retained by this instance.
     */
    SeatScene3D *guiScene_ = nullptr;
    /**
     * @brief Gui render timer retained by this instance.
     */
    QTimer guiRenderTimer_;
    /**
     * @brief Renders gui scene.
     */
    void renderGuiScene();
    /**
     * @brief Loads preferences.
     */
    void loadPreferences();
    /**
     * @brief Saves preferences.
     */
    void savePreferences();
    /**
     * @brief Applies layout preferences.
     */
    void applyLayoutPreferences();
    /**
     * @brief Saves window geometry.
     */
    void saveWindowGeometry();
    /**
     * @brief Reports whether local input.
     */
    void cancelLocalInput();
    /**
     * @brief Performs trigger hotkey for attendant window.
     * @param action Action supplied by the caller.
     */
    void triggerHotkey(int action);
    /**
     * @brief Refreshes attendant window.
     */
    void refresh();
    /**
     * @brief Displays softkey settings.
     */
    void showSoftkeySettings();
    /**
     * @brief Requests softkey.
     * @param function Configured controller function code.
     */
    void requestSoftkey(int function);
};
} // namespace attendant
