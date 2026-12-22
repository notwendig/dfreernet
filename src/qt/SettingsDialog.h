/**
 * @file SettingsDialog.h
 * @brief Editor for application preferences and display bindings.
 */
#pragma once
#include "AppSettings.h"
#include "app_settings.h"
#include <QDialog>
#include <QPointer>
#include <functional>
#include <vector>

class QListWidget;
class QStackedWidget;
class QComboBox;
class QSpinBox;
class QCheckBox;
class QLineEdit;
class QLabel;
class QFormLayout;

namespace rnet::qt {
/**
 * @brief Editor for application preferences and display bindings.
 */
class SettingsDialog final : public QDialog {
    /**
     * @brief Settings retained by this instance.
     */
    AppSettings settings_;
    /**
     * @brief Tabs retained by this instance.
     */
    QListWidget *tabs_ = nullptr; /**
                                   * @brief Pages retained by this instance.
                                   */
    QStackedWidget *pages_ = nullptr;
    /**
     * @brief Language retained by this instance.
     */
    QComboBox *language_, *access_ /**< @brief Access value or retained state. */,
        *interface_ /**< @brief Interface value or retained state. */;
    /**
     * @brief Duration retained by this instance.
     */
    QSpinBox *duration_, *undo_ /**< @brief Undo value or retained state. */,
        *toolbarIcons_ /**< @brief Toolbar icons value or retained state. */,
        *itemIcons_ /**< @brief Item icons value or retained state. */,
        *font_ /**< @brief Font value or retained state. */,
        *heartbeatTimeout_ /**< @brief Heartbeat timeout value or retained state. */,
        *liveInterval_ /**< @brief Live interval value or retained state. */,
        *liveDuration_ /**< @brief Live duration value or retained state. */,
        *canBitrate_ /**< @brief Can bitrate value or retained state. */;
    /**
     * @brief Details retained by this instance.
     */
    QCheckBox *details_, *heartbeat_ /**< @brief Heartbeat value or retained state. */,
        *keepAwake_ /**< @brief Keep awake value or retained state. */,
        *showAll_ /**< @brief Show all value or retained state. */,
        *liveSignal_ /**< @brief Live signal value or retained state. */,
        *toolbarIconsOnly_ /**< @brief Toolbar icons only value or retained state. */,
        *configureCanOnStartup_ /**< @brief Configure can on startup value or retained state. */;
    /**
     * @brief Working retained by this instance.
     */
    QLineEdit *working_, *backup_ /**< @brief Backup value or retained state. */,
        *exports_ /**< @brief Exports value or retained state. */,
        *logs_ /**< @brief Logs value or retained state. */;
    /**
     * @brief Error retained by this instance.
     */
    QLabel *error_;

    /**
     * @brief Local aggregate holding binding.
     */
    struct Binding {              /**
                                   * @brief Object retained by this instance.
                                   */
        QPointer<QObject> object; /**
                                   * @brief Property retained by this instance.
                                   */
        QByteArray property, source /**< @brief Source value or retained state. */;
    };

    /**
     * @brief Texts retained by this instance.
     */
    std::vector<Binding> texts_;
    /**
     * @brief Binds settings dialog.
     * @param object Object identifier or borrowed Qt object.
     * @param property Property supplied by the caller.
     * @param source Source supplied by the caller.
     */
    void bind(QObject *object, const char *property, const char *source);
    /**
     * @brief Returns the page value.
     * @param title Title supplied by the caller.
     * @return The page result.
     */
    QFormLayout *page(const char *title);
    /**
     * @brief Returns the directory value.
     * @param form Form supplied by the caller.
     * @param label User-visible label.
     * @param name Display, object or resource name.
     * @param value Value to read, display or apply.
     * @return The directory result.
     */
    QLineEdit *directory(QFormLayout *form, const char *label, const char *name,
                         const QString &value);
    /**
     * @brief Updates translated labels for settings dialog.
     */
    void retranslate();
    /**
     * @brief Validates and applies the supplied input without bypassing the state barriers.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool apply();

  public:
    /**
     * @brief Constructs editor for application preferences and display bindings.
     * @param settings Settings supplied by the caller.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit SettingsDialog(const AppSettings &settings, QWidget *parent = nullptr);
    /**
     * @brief Applied retained by this instance.
     */
    std::function<void(const AppSettings &)> applied;

  protected:
    /**
     * @brief Performs change event for settings dialog.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;
};
} // namespace rnet::qt
