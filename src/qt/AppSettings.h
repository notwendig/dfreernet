/**
 * @file AppSettings.h
 * @brief Persisted application preferences and window placement.
 */
#pragma once
#include <QString>

class QScreen;

namespace rnet::qt {
/**
 * @brief Persisted application preferences and window placement.
 */
struct AppSettings {
    /**
     * @brief Language retained by this instance.
     */
    QString language = "en_US",
            canInterface /**< @brief Can interface value or retained state. */ = "can0";
    /**
     * @brief Working directory retained by this instance.
     */
    QString workingDirectory,
        backupDirectory /**< @brief Backup directory value or retained state. */,
        exportDirectory /**< @brief Export directory value or retained state. */,
        logDirectory /**< @brief Log directory value or retained state. */;
    /**
     * @brief Max live signal interval seconds retained by this instance.
     */
    static constexpr int maxLiveSignalIntervalSeconds = 86400;
    /**
     * @brief Max live signal duration seconds retained by this instance.
     */
    static constexpr int maxLiveSignalDurationSeconds = 3600;
    /**
     * @brief Live signal interval seconds retained by this instance.
     */
    int liveSignalIntervalSeconds = 300;
    /**
     * @brief Live signal duration seconds retained by this instance.
     */
    int liveSignalDurationSeconds = 60;
    /**
     * @brief Access level retained by this instance.
     */
    int accessLevel = 1,
        monitorSeconds /**< @brief Monitor seconds value or retained state. */ = 10,
        undoLimit /**< @brief Undo limit value or retained state. */ = 100,
        toolbarIconSize /**< @brief Toolbar icon size value or retained state. */ = 24,
        itemIconSize /**< @brief Item icon size value or retained state. */ = 18,
        fontSize /**< @brief Font size value or retained state. */ = 0,
        heartbeatTimeoutMs /**< @brief Heartbeat timeout ms value or retained state. */ = 1500;
    /**
     * @brief Can bitrate retained by this instance.
     */
    int canBitrate = 125000;
    /**
     * @brief Toolbar icons only retained by this instance.
     */
    bool toolbarIconsOnly = false;
    /**
     * @brief Show all parameters retained by this instance.
     */
    bool showAllParameters = true,
         liveSignalEnabled /**< @brief Live signal enabled value or retained state. */ = false,
         profileTableView /**< @brief Profile table view value or retained state. */ = false,
         moduleGroupView /**< @brief Module group view value or retained state. */ = false;
    /**
     * @brief Show details retained by this instance.
     */
    bool showDetails = true,
         heartbeatEnabled /**< @brief Heartbeat enabled value or retained state. */ = true,
         keepAwake /**< @brief Keep awake value or retained state. */ = true,
         configureCanOnStartup /**< @brief Configure can on startup value or retained state. */ =
             false;
    /**
     * @brief Returns the defaults value.
     * @return The defaults result.
     */
    static AppSettings defaults();
    /**
     * @brief Loads and validates the supplied configuration or document.
     * @return The load result.
     */
    static AppSettings load();
    /**
     * @brief Returns save for this app settings.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void save() const;
    /**
     * @brief Returns validated for this app settings.
     * @return The validated result.
     * @throws UiError If input validation or the underlying operation fails.
     */
    AppSettings validated() const;
    /**
     * @brief Returns new backup directory for this app settings.
     * @param prefix Prefix supplied by the caller.
     * @return The new backup directory result.
     * @throws UiError If input validation or the underlying operation fails.
     */
    QString newBackupDirectory(const QString &prefix) const;
};
} // namespace rnet::qt
