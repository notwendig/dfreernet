/**
 * @file Window.h
 * @brief Desktop editor window coordinating document views and bounded controller operations.
 */
#pragma once
#include "../catalog/ParameterCatalog.h"
#include "../document/DocumentValue.h"
#include "../document/RnetDocument.h"
#include "../pe/MenuItem.h"
#include "../pe_image.h"
#include "../values.h"
#include "AppSettings.h"
#include "CanSendQueue.h"
#include "Filter.h"
#include "RnetClockValue.h"
#include "RnetDistanceValue.h"
#include "TableModel.h"
#include "app_settings.h"
#include "icons.h"
#include "rnet_clock.h"
#include "rnet_distance.h"
#include <QAbstractTableModel>
#include <QElapsedTimer>
#include <QMainWindow>
#include <QPointer>
#include <QProcess>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

class QTreeWidget;
class QTreeWidgetItem;
class QTableView;
class QLineEdit;
class QPlainTextEdit;
class QDialog;
class QDockWidget;
class QListWidget;
class QComboBox;
class QLabel;
class QPushButton;
class QAction;
class QScreen;
class QMenu;
class QSocketNotifier;
class QTimer;
class QSplitter;
struct can_frame;

namespace rnet::qt {
class CanFrameTable;

class CanViewControls;

class CanHeartbeatIndicator;

class SleepInhibitor;

class HazardBlinkCycle;

/**
 * @brief Desktop editor window coordinating document views and bounded controller operations.
 */
class Window final : public QMainWindow {
    friend class WindowTest;

  public:
    /**
     * @brief Constructs desktop editor window coordinating document views and bounded controller
     * operations.
     * @param output Operation output or destination path.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @throws UiError If input validation or the underlying operation fails.
     */
    explicit Window(const QString &output, QWidget *parent = nullptr);
    /**
     * @brief Releases the resources owned by this window instance.
     */
    ~Window() override;
    /**
     * @brief Opens document.
     * @param name Display, object or resource name.
     */
    void openDocument(const QString &name);
    /**
     * @brief Saves as.
     * @param name Display, object or resource name.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void saveAs(const QString &name);
    /**
     * @brief Saves window.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void save();
    /**
     * @brief Applies edit.
     * @param index Item or byte position.
     * @param input Input supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void applyEdit(int index, const QString &input);
    /**
     * @brief Performs undo for window.
     */
    void undo();
    /**
     * @brief Updates access.
     * @param level Level supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void setAccess(AccessLevel level);
    /**
     * @brief Displays values.
     */
    void showValues();
    /**
     * @brief Displays catalog.
     */
    void showCatalog();
    /**
     * @brief Displays repository.
     */
    void showRepository();
    /**
     * @brief Displays resources.
     */
    void showResources();
    /**
     * @brief Restores window placement.
     */
    void restoreWindowPlacement();
    /**
     * @brief Starts blink cycle.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void startBlinkCycle();
    /**
     * @brief Requests blink cycle.
     */
    void requestBlinkCycle();
    /**
     * @brief Returns heartbeat receiving for this window.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool heartbeatReceiving() const;
    /**
     * @brief Returns value count for this window.
     * @return The value count result.
     */
    int valueCount() const;
    /**
     * @brief Returns warning count for this window.
     * @return The warning count result.
     */
    int warningCount() const;
    /**
     * @brief Returns file count for this window.
     * @return The file count result.
     */
    int fileCount() const;
    /**
     * @brief Returns document for this window.
     * @return The document result.
     */
    const RnetDocument *document() const;
    /**
     * @brief Returns access for this window.
     * @return The access result.
     */
    AccessLevel access() const;
    /**
     * @brief Returns document path for this window.
     * @return The document path result.
     */
    QString documentPath() const;
    /**
     * @brief Returns model for this window.
     * @return The model result.
     */
    TableModel *model() const;
    /**
     * @brief Returns filter for this window.
     * @return The filter result.
     */
    Filter *filter() const;
    /**
     * @brief Performs export csv for window.
     * @param name Display, object or resource name.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void exportCsv(const QString &name);
    /**
     * @brief Starts monitor.
     * @param interface SocketCAN interface name.
     * @param milliseconds Milliseconds supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void startMonitor(const QString &interface, int milliseconds = 10000);
    /**
     * @brief Starts controller read.
     * @param interface SocketCAN interface name.
     * @param destination Destination supplied by the caller.
     * @param stationaryConfirmed Stationary confirmed supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void startControllerRead(const QString &interface, const QString &destination,
                             bool stationaryConfirmed);
    /**
     * @brief Starts controller write.
     * @param interface SocketCAN interface name.
     * @param destination Destination supplied by the caller.
     * @param stationaryConfirmed Stationary confirmed supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void startControllerWrite(const QString &interface, const QString &destination,
                              bool stationaryConfirmed);
    /**
     * @brief Returns monitoring for this window.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool monitoring() const;
    /**
     * @brief Returns received frames for this window.
     * @return The received frames result.
     */
    quint64 receivedFrames() const;

  protected:
    /**
     * @brief Handles window closure and any required control-return barrier.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void closeEvent(QCloseEvent *event) override;
    /**
     * @brief Performs change event for window.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;
    /**
     * @brief Filters events relevant to this component.
     * @param object Object identifier or borrowed Qt object.
     * @param event Borrowed Qt event, valid for this callback only.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool eventFilter(QObject *object, QEvent *event) override;

  private:
    /**
     * @brief Catalog retained by this instance.
     */
    ParameterCatalog catalog_;
    /**
     * @brief Output retained by this instance.
     */
    QString output_, documentPath_ /**< @brief Document path value or retained state. */;
    /**
     * @brief Owned retained by this instance.
     */
    bool owned_ = false, valuesView_ /**< @brief Values view value or retained state. */ = false;
    /** @brief Supported states or choices for view. */
    enum class View { /** @brief Values state or value. */ Values,
                      /** @brief Catalog state or value. */ Catalog,
                      /** @brief Repository state or value. */ Repository,
                      /** @brief Resources state or value. */ Resources,
                      /** @brief Monitor state or value. */ Monitor };
    /**
     * @brief View retained by this instance.
     */
    View view_ = View::Values;
    /**
     * @brief Ui ready retained by this instance.
     */
    bool uiReady_ = false;

    /**
     * @brief Local aggregate holding text binding.
     */
    struct TextBinding {
        /**
         * @brief Object retained by this instance.
         */
        QPointer<QObject> object;
        /**
         * @brief Property retained by this instance.
         */
        QByteArray property;
        /**
         * @brief Source retained by this instance.
         */
        QByteArray source;
    };

    /**
     * @brief Text bindings retained by this instance.
     */
    std::vector<TextBinding> textBindings_;
    /**
     * @brief Language actions retained by this instance.
     */
    std::vector<QAction *> languageActions_;
    /**
     * @brief Document retained by this instance.
     */
    std::unique_ptr<RnetDocument> document_;
    /**
     * @brief Saved retained by this instance.
     */
    Bytes saved_, controllerBaseline_ /**< @brief Controller baseline value or retained state. */;
    /**
     * @brief Values retained by this instance.
     */
    std::vector<DocumentValue> values_;
    /**
     * @brief Warnings retained by this instance.
     */
    std::vector<std::string> warnings_;
    /**
     * @brief Undo retained by this instance.
     */
    std::vector<Bytes> undo_;
    /**
     * @brief Settings retained by this instance.
     */
    AppSettings settings_;
    /**
     * @brief Blink cycle retained by this instance.
     */
    HazardBlinkCycle *blinkCycle_ = nullptr;
    /**
     * @brief Blink action retained by this instance.
     */
    QAction *blinkAction_ = nullptr;
    /**
     * @brief Blink label retained by this instance.
     */
    QLabel *blinkLabel_ = nullptr,
           *accessLabel_ /**< @brief Access label value or retained state. */ = nullptr;

    /**
     * @brief Updates blink state.
     */
    void updateBlinkState();
    /**
     * @brief Sleep inhibitor retained by this instance.
     */
    SleepInhibitor *sleepInhibitor_ = nullptr;
    /**
     * @brief Sleep label retained by this instance.
     */
    QLabel *sleepLabel_ = nullptr;
    /**
     * @brief Sleep status retained by this instance.
     */
    QString sleepStatus_;
    /**
     * @brief Heartbeat retained by this instance.
     */
    CanHeartbeatIndicator *heartbeat_ = nullptr;
    /**
     * @brief Rnet date label retained by this instance.
     */
    QLabel *rnetDateLabel_ = nullptr,
           *rnetClockLabel_ /**< @brief Rnet clock label value or retained state. */ = nullptr;
    /**
     * @brief Rnet clock retained by this instance.
     */
    RnetClockValue rnetClock_;
    /**
     * @brief Rnet clock age retained by this instance.
     */
    QElapsedTimer rnetClockAge_;
    /**
     * @brief Pending rnet clock retained by this instance.
     */
    QDateTime pendingRnetClock_;
    /**
     * @brief Pending rnet clock age retained by this instance.
     */
    QElapsedTimer pendingRnetClockAge_;
    /**
     * @brief Rnet distance retained by this instance.
     */
    RnetDistanceValue rnetDistance_;
    /**
     * @brief Rnet distance age retained by this instance.
     */
    QElapsedTimer rnetDistanceAge_;
    /**
     * @brief Pending distance reset retained by this instance.
     */
    int pendingDistanceReset_ = 0;
    /**
     * @brief Pending distance age retained by this instance.
     */
    QElapsedTimer pendingDistanceAge_;
    /**
     * @brief Updates rnet clock status.
     */
    void updateRnetClockStatus();
    /**
     * @brief Displays clock settings.
     */
    void showClockSettings();
    /**
     * @brief Displays distance.
     */
    void showDistance();
    /**
     * @brief Displays system timers.
     */
    void showSystemTimers();
    /**
     * @brief System timer reply retained by this instance.
     */
    std::function<void(const can_frame &)> systemTimerReply_;
    /**
     * @brief Displays system logs.
     */
    void showSystemLogs();
    /**
     * @brief Displays diagnostics.
     */
    void showDiagnostics();
    /**
     * @brief Performs observe diagnostics for window.
     * @param frame CAN identifier and payload to process.
     */
    void observeDiagnostics(const can_frame &frame);
    /**
     * @brief Diagnostic received at retained by this instance.
     */
    QDateTime diagnosticReceivedAt_;
    /**
     * @brief Diagnostic details retained by this instance.
     */
    QString diagnosticDetails_;
    /**
     * @brief Reads system logs.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void readSystemLogs();
    /**
     * @brief Requests system log entry.
     * @param selectIndex Select index supplied by the caller.
     */
    void requestSystemLogEntry(bool selectIndex);
    /**
     * @brief Performs receive system logs reply for window.
     * @param frame CAN identifier and payload to process.
     */
    void receiveSystemLogsReply(const can_frame &frame);
    /**
     * @brief Finishes system logs read.
     * @param status Status supplied by the caller.
     */
    void finishSystemLogsRead(const QString &status);
    /**
     * @brief System logs dock retained by this instance.
     */
    QDockWidget *systemLogsDock_ = nullptr;
    /**
     * @brief System logs status retained by this instance.
     */
    QLabel *systemLogsStatus_ = nullptr;
    /**
     * @brief System logs read retained by this instance.
     */
    QPushButton *systemLogsRead_ = nullptr;
    /**
     * @brief System logs timeout retained by this instance.
     */
    QTimer *systemLogsTimeout_ = nullptr;
    /**
     * @brief System logs entries retained by this instance.
     */
    QListWidget *systemLogsEntries_ = nullptr;
    /**
     * @brief System log index retained by this instance.
     */
    unsigned systemLogIndex_ = 0;
    /**
     * @brief Waiting for system log entry retained by this instance.
     */
    bool waitingForSystemLogEntry_ = false;
    /**
     * @brief Clears rnet distance.
     * @param total Total supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void clearRnetDistance(bool total);
    /**
     * @brief Updates rnet clock to host time.
     */
    void setRnetClockToHostTime();
    /**
     * @brief Updates rnet clock.
     * @param target Target supplied by the caller.
     * @param computerTime Computer time supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void setRnetClock(const QDateTime &target, bool computerTime);
    /**
     * @brief Details action retained by this instance.
     */
    QAction *detailsAction_ = nullptr;
    /**
     * @brief Parameter help action retained by this instance.
     */
    QAction *parameterHelpAction_ = nullptr;
    /**
     * @brief List view action retained by this instance.
     */
    QAction *listViewAction_ = nullptr,
            *profileViewAction_ /**< @brief Profile view action value or retained state. */ =
                nullptr,
            *moduleViewAction_ /**< @brief Module view action value or retained state. */ = nullptr;
    /**
     * @brief Save columns action retained by this instance.
     */
    QAction *saveColumnsAction_ = nullptr,
            *loadColumnsAction_ /**< @brief Load columns action value or retained state. */ =
                nullptr,
            *resetColumnsAction_ /**< @brief Reset columns action value or retained state. */ =
                nullptr;
    /**
     * @brief Access retained by this instance.
     */
    AccessLevel access_ = AccessLevel::Dealer;
    /**
     * @brief Model retained by this instance.
     */
    TableModel *model_ = nullptr;
    /**
     * @brief Proxy retained by this instance.
     */
    Filter *proxy_ = nullptr;
    /**
     * @brief Tree retained by this instance.
     */
    QTreeWidget *tree_ = nullptr;
    /**
     * @brief Table retained by this instance.
     */
    QTableView *table_ = nullptr,
               *accessTable_ /**< @brief Access table value or retained state. */ = nullptr;
    /**
     * @brief Column save timer retained by this instance.
     */
    QTimer *columnSaveTimer_ = nullptr;
    /**
     * @brief Column layout busy retained by this instance.
     */
    bool columnLayoutBusy_ = false,
         columnLayoutReady_ /**< @brief Column layout ready value or retained state. */ = false;
    /**
     * @brief Pending column states retained by this instance.
     */
    std::map<QString, QByteArray> pendingColumnStates_;
    /**
     * @brief Search retained by this instance.
     */
    QLineEdit *search_ = nullptr;
    /**
     * @brief Details retained by this instance.
     */
    QPlainTextEdit *details_ = nullptr;
    /**
     * @brief Main splitter retained by this instance.
     */
    QSplitter *mainSplitter_ = nullptr;
    /**
     * @brief Content splitter retained by this instance.
     */
    QSplitter *contentSplitter_ = nullptr;
    /**
     * @brief Details task splitter retained by this instance.
     */
    QSplitter *detailsTaskSplitter_ = nullptr;
    /**
     * @brief Bottom splitter retained by this instance.
     */
    QSplitter *bottomSplitter_ = nullptr;
    /**
     * @brief Can dump retained by this instance.
     */
    QPlainTextEdit *canDump_ = nullptr;
    /**
     * @brief Can count table retained by this instance.
     */
    CanFrameTable *canCountTable_ = nullptr;
    /**
     * @brief Can dump header retained by this instance.
     */
    QLabel *canDumpHeader_ = nullptr;
    /**
     * @brief Can dump controls retained by this instance.
     */
    CanViewControls *canDumpControls_ = nullptr;
    /**
     * @brief Live dump lines retained by this instance.
     */
    QStringList liveDumpLines_;
    /**
     * @brief System test dialog retained by this instance.
     */
    QPointer<QDialog> systemTestDialog_;
    /**
     * @brief System test table retained by this instance.
     */
    CanFrameTable *systemTestTable_ = nullptr;
    /**
     * @brief System test controls retained by this instance.
     */
    CanViewControls *systemTestControls_ = nullptr;
    /**
     * @brief System test dump retained by this instance.
     */
    QPlainTextEdit *systemTestDump_ = nullptr;
    /**
     * @brief System test lines retained by this instance.
     */
    QStringList systemTestLines_;
    /**
     * @brief System test info retained by this instance.
     */
    QLabel *systemTestInfo_ = nullptr;
    /**
     * @brief System test command retained by this instance.
     */
    unsigned systemTestCommand_ = 0;
    /**
     * @brief Banner retained by this instance.
     */
    QLabel *banner_ = nullptr;
    /**
     * @brief Edit retained by this instance.
     */
    QPushButton *edit_ = nullptr;
    /**
     * @brief Undo button retained by this instance.
     */
    QPushButton *undoButton_ = nullptr;
    /**
     * @brief Actions retained by this instance.
     */
    std::map<unsigned, QAction *> actions_;
    /**
     * @brief Role actions retained by this instance.
     */
    std::vector<QAction *> roleActions_;
    /**
     * @brief Process retained by this instance.
     */
    QProcess *process_ = nullptr;
    /**
     * @brief Process text retained by this instance.
     */
    QString processText_, taskDirectory_ /**< @brief Task directory value or retained state. */;
    /**
     * @brief Config task retained by this instance.
     */
    bool configTask_ = false, writeTask_ /**< @brief Write task value or retained state. */ = false,
         cancelRequested_ /**< @brief Cancel requested value or retained state. */ = false;
    /**
     * @brief Task log retained by this instance.
     */
    QPlainTextEdit *taskLog_ = nullptr;
    /**
     * @brief Cancel retained by this instance.
     */
    QPushButton *cancel_ = nullptr;
    /**
     * @brief Task panel retained by this instance.
     */
    QWidget *taskPanel_ = nullptr;
    /**
     * @brief Monitor active retained by this instance.
     */
    bool monitorActive_ = false;
    // The Qt process owns one bound CAN socket. Live views and UI commands share it.
    /**
     * @brief Live dump fd retained by this instance.
     */
    int liveDumpFd_ = -1,
        liveDumpIndex_ /**< @brief Live dump index value or retained state. */ = 0;
    /**
     * @brief Can sender retained by this instance.
     */
    CanSendQueue canSender_;
    /**
     * @brief Live dump notifier retained by this instance.
     */
    QSocketNotifier *liveDumpNotifier_ = nullptr;
    /**
     * @brief Live dump retry retained by this instance.
     */
    QTimer *liveDumpRetry_ = nullptr;
    /**
     * @brief Live dump interface retained by this instance.
     */
    QString liveDumpInterface_;
    /**
     * @brief Monitor timer retained by this instance.
     */
    QTimer *monitorTimer_ = nullptr;
    /**
     * @brief Frame count retained by this instance.
     */
    quint64 frameCount_ = 0;

    /**
     * @brief Local aggregate holding observed.
     */
    struct Observed {
        /**
         * @brief Count retained by this instance.
         */
        quint64 count = 0;
        /**
         * @brief Data retained by this instance.
         */
        QByteArray data;
    };

    /**
     * @brief Observed retained by this instance.
     */
    std::map<unsigned, Observed> observed_;
    /**
     * @brief Performs log for window.
     * @param text Input or display text.
     */
    void log(const QString &text);
    /**
     * @brief Performs guarded for window.
     * @param fn Fn supplied by the caller.
     */
    void guarded(const std::function<void()> &fn);
    /**
     * @brief Updates actions.
     */
    void updateActions();
    /**
     * @brief Updates title.
     */
    void updateTitle();
    /**
     * @brief Creates menu.
     * @param entries Entries supplied by the caller.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @return The make menu result.
     */
    QMenu *makeMenu(const std::vector<MenuItem> &entries, QMenu *parent = nullptr);
    /**
     * @brief Loads document.
     * @param name Display, object or resource name.
     * @param replacementApproved Replacement approved supplied by the caller.
     */
    void loadDocument(const QString &name, bool replacementApproved);
    /**
     * @brief Performs register static texts for window.
     */
    void registerStaticTexts();
    /**
     * @brief Updates translated labels for ui.
     */
    void retranslateUi();
    /**
     * @brief Displays monitor capture.
     * @param record Record supplied by the caller.
     */
    void showMonitorCapture(bool record = true);
    /**
     * @brief Builds ui.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void buildUi();
    /**
     * @brief Opens settings.
     */
    void openSettings();
    /**
     * @brief Applies preferences.
     */
    void applyPreferences();
    /**
     * @brief Updates sleep status.
     */
    void updateSleepStatus();
    /**
     * @brief Builds groups.
     */
    void buildGroups();
    /**
     * @brief Builds profile groups.
     * @param selection Selection supplied by the caller.
     */
    void buildProfileGroups(const QString &selection);
    /**
     * @brief Builds module groups.
     * @param selection Selection supplied by the caller.
     */
    void buildModuleGroups(const QString &selection);
    /**
     * @brief Performs sync access column for window.
     */
    void syncAccessColumn();
    /**
     * @brief Returns column layout key for this window.
     * @return The column layout key result.
     */
    QString columnLayoutKey() const;
    /**
     * @brief Restores saved columns.
     */
    void restoreSavedColumns();
    /**
     * @brief Resets column order.
     */
    void resetColumnOrder();
    /**
     * @brief Saves columns.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void saveColumns();
    /**
     * @brief Loads columns.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void loadColumns();
    /**
     * @brief Resets columns.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void resetColumns();
    /**
     * @brief Performs queue column save for window.
     */
    void queueColumnSave();
    /**
     * @brief Performs flush column save for window.
     */
    void flushColumnSave();
    /**
     * @brief Resets group.
     * @param show Show supplied by the caller.
     */
    void resetGroup(bool show);
    /**
     * @brief Renders values.
     * @param preserveContext Preserve context supplied by the caller.
     */
    void renderValues(bool preserveContext = false);
    /**
     * @brief Renders profile values.
     * @param preserveContext Preserve context supplied by the caller.
     */
    void renderProfileValues(bool preserveContext);
    /**
     * @brief Updates document banner.
     */
    void updateDocumentBanner();
    /**
     * @brief Performs edit selected for window.
     */
    void editSelected();
    /**
     * @brief Performs commit pending value editor for window.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void commitPendingValueEditor();
    /**
     * @brief Performs selected for window.
     */
    void selected();
    /**
     * @brief Displays parameter help.
     */
    void showParameterHelp();
    /**
     * @brief Displays about.
     */
    void showAbout();
    /**
     * @brief Performs command for window.
     * @param id Protocol, parameter or resource identifier.
     */
    void command(unsigned id);
    /**
     * @brief Finishes changes.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool finishChanges();
    /**
     * @brief Closes document.
     */
    void closeDocument();
    /**
     * @brief Returns busy for this window.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool busy() const;
    /**
     * @brief Selects open.
     */
    void selectOpen();
    /**
     * @brief Selects save as.
     */
    void selectSaveAs();
    /**
     * @brief Selects export.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void selectExport();
    /**
     * @brief Decodes rnd.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void decodeRnd();
    /**
     * @brief Selects interface.
     * @return The select interface result.
     */
    QString selectInterface();
    /**
     * @brief Requests configuration.
     */
    void requestConfiguration();
    /**
     * @brief Requests controller write.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void requestControllerWrite();
    /**
     * @brief Requests identities.
     */
    void requestIdentities();
    /**
     * @brief Starts tool.
     * @param tool Tool supplied by the caller.
     * @param args Args supplied by the caller.
     * @param config Config supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void startTool(const QString &tool, const QStringList &args, bool config);
    /**
     * @brief Performs process finished for window.
     * @param code Protocol code or raw value.
     * @param status Status supplied by the caller.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void processFinished(int code, QProcess::ExitStatus status);
    /**
     * @brief Reports whether task.
     */
    void cancelTask();
    /**
     * @brief Performs record monitor frame for window.
     * @param frame CAN identifier and payload to process.
     */
    void recordMonitorFrame(const can_frame &frame);
    /**
     * @brief Sends can frame.
     * @param frame CAN identifier and payload to process.
     * @throws UiError If input validation or the underlying operation fails.
     */
    void sendCanFrame(const can_frame &frame);
    /**
     * @brief Performs configure live can dump for window.
     * @param interface SocketCAN interface name.
     */
    void configureLiveCanDump(const QString &interface);
    /**
     * @brief Performs ensure live can dump for window.
     */
    void ensureLiveCanDump();
    /**
     * @brief Performs receive live can dump for window.
     */
    void receiveLiveCanDump();
    /**
     * @brief Refreshes live can dump.
     */
    void refreshLiveCanDump();
    /**
     * @brief Displays system test.
     * @param command Command supplied by the caller.
     */
    void showSystemTest(unsigned command);
    /**
     * @brief Refreshes system test.
     */
    void refreshSystemTest();
    /**
     * @brief Closes live can dump.
     */
    void closeLiveCanDump();
    /**
     * @brief Stops monitor.
     * @param show Show supplied by the caller.
     */
    void stopMonitor(bool show = true);
    /**
     * @brief Performs hardware info for window.
     */
    void hardwareInfo();
};
} // namespace rnet::qt
