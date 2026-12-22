/**
 * @file AttendantController.h
 * @brief Linux bgm coordinator for registration, confirmed ownership and neutral-safe input.
 */
#pragma once
#include "AttendantState.h"
#include "BatteryStatus.h"
#include "CanControl.h"
#include "CanObserver.h"
#include "CanTransmitter.h"
#include "ConfigurationRead.h"
#include "ConfiguredNames.h"
#include "Input.h"
#include "ModuleEnrollment.h"
#include "RegisteredResume.h"
#include "SeatingSelection.h"
#include "StartupConfig.h"
#include "StartupReady.h"
#include "State.h"
#include "attendant_state.h"
#include "can_transmitter.h"
#include "seating_selection.h"
#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QTimer>

namespace attendant {
/**
 * @brief Linux BGM coordinator for registration, confirmed ownership and neutral-safe input.
 */
class AttendantController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString benchSerial READ benchSerial NOTIFY changed)
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    Q_PROPERTY(bool powered READ powered NOTIFY changed)
    Q_PROPERTY(bool attendantControl READ attendantControl NOTIFY changed)
    Q_PROPERTY(bool held READ held NOTIFY changed)
    Q_PROPERTY(bool controlsEnabled READ controlsEnabled NOTIFY changed)
    Q_PROPERTY(bool controlSuspended READ controlSuspended NOTIFY changed)
    Q_PROPERTY(bool remoteInputActive READ remoteInputActive NOTIFY changed)
    Q_PROPERTY(int profile READ profile CONSTANT)
    Q_PROPERTY(int modeNumber READ modeNumber NOTIFY changed)
    Q_PROPERTY(int inputX READ inputX NOTIFY changed)
    Q_PROPERTY(int inputY READ inputY NOTIFY changed)
    Q_PROPERTY(int outputX READ outputX NOTIFY changed)
    Q_PROPERTY(int outputY READ outputY NOTIFY changed)
    Q_PROPERTY(int inputLimit READ inputLimit NOTIFY changed)
    Q_PROPERTY(QString canInterface READ canInterface WRITE setCanInterface NOTIFY changed)
    Q_PROPERTY(bool canConnected READ canConnected NOTIFY changed)
    Q_PROPERTY(bool canTxAllowed READ canTxAllowed CONSTANT)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY changed)
    Q_PROPERTY(bool canTxConnected READ canTxConnected NOTIFY changed)
    Q_PROPERTY(QString canTxCount READ canTxCount NOTIFY changed)
    Q_PROPERTY(QString canCount READ canCount NOTIFY changed)
  public:
    /**
     * @brief Constructs linux bgm coordinator for registration, confirmed ownership and
     * neutral-safe input.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit AttendantController(QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this attendant controller instance.
     */
    ~AttendantController() override;
    /**
     * @brief Returns bench serial for this attendant controller.
     * @return The value or result described by this operation.
     */
    QString benchSerial() const;
    /**
     * @brief Returns status text for this attendant controller.
     * @return The value or result described by this operation.
     */
    QString statusText() const;
    /**
     * @brief Returns detail for this attendant controller.
     * @return The value or result described by this operation.
     */
    QString detail() const;
    /**
     * @brief Returns powered for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool powered() const;
    /**
     * @brief Returns attendant control for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool attendantControl() const;
    /**
     * @brief Returns held for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool held() const;
    /**
     * @brief Returns remote controls available for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool remoteControlsAvailable() const;
    /**
     * @brief Returns controls enabled for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool controlsEnabled() const;
    /**
     * @brief Returns remote input active for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool remoteInputActive() const;
    /**
     * @brief Begins remote input.
     * @return The value or result described by this operation.
     */
    bool beginRemoteInput();
    /**
     * @brief Ends remote input.
     */
    void endRemoteInput();
    /**
     * @brief Requests remote return.
     */
    void requestRemoteReturn();
    /**
     * @brief Returns the release remote input value.
     * @return The value or result described by this operation.
     */
    bool releaseRemoteInput();
    /**
     * @brief Updates remote axes.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void setRemoteAxes(double x, double y);
    /**
     * @brief Updates remote speed.
     * @param percent Requested speed percentage within the supported bounds.
     */
    void setRemoteSpeed(int percent);
    /**
     * @brief Returns control suspended for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool controlSuspended() const;
    /**
     * @brief Reports whether resume control.
     * @return The value or result described by this operation.
     */
    bool canResumeControl() const;
    /**
     * @brief Returns suspension complete for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool suspensionComplete() const;
    /**
     * @brief Updates control suspended.
     * @param suspended Suspended supplied by the caller.
     */
    Q_INVOKABLE void setControlSuspended(bool suspended);
    /**
     * @brief Returns profile for this attendant controller.
     * @return The value or result described by this operation.
     */
    int profile() const;
    /**
     * @brief Returns mode number for this attendant controller.
     * @return The value or result described by this operation.
     */
    int modeNumber() const;
    /**
     * @brief Returns seat axis for this attendant controller.
     * @return The value or result described by this operation.
     */
    SeatAxis seatAxis() const;
    /**
     * @brief Returns seat selection revision for this attendant controller.
     * @return The value or result described by this operation.
     */
    quint64 seatSelectionRevision() const;
    /**
     * @brief Returns configured mode name for this attendant controller.
     * @return The value or result described by this operation.
     */
    QString configuredModeName() const;
    /**
     * @brief Returns configured profile name for this attendant controller.
     * @return The value or result described by this operation.
     */
    QString configuredProfileName() const;
    /**
     * @brief Returns configured axis name for this attendant controller.
     * @return The value or result described by this operation.
     */
    QString configuredAxisName() const;
    /**
     * @brief Returns seat display map for this attendant controller.
     * @return The value or result described by this operation.
     */
    QJsonObject seatDisplayMap() const;
    /**
     * @brief Returns seat availability map for this attendant controller.
     * @return The value or result described by this operation.
     */
    QJsonObject seatAvailabilityMap() const;
    /**
     * @brief Returns uses ics seating for this attendant controller.
     * @return The value or result described by this operation.
     */
    bool usesIcsSeating() const;
    /**
     * @brief Returns softkey configuration for this attendant controller.
     * @return The value or result described by this operation.
     */
    QJsonObject softkeyConfiguration() const;
    /**
     * @brief Returns the supports button function value.
     * @param function Configured controller function code.
     * @return The value or result described by this operation.
     */
    static bool supportsButtonFunction(int function);
    /**
     * @brief Returns the invoke button function value.
     * @param function Configured controller function code.
     * @return The value or result described by this operation.
     */
    bool invokeButtonFunction(int function);
    /**
     * @brief Steps speed.
     * @param direction Direction supplied by the caller.
     */
    void stepSpeed(int direction);
    /**
     * @brief Returns seat picture mask for this attendant controller.
     * @return The value or result described by this operation.
     */
    unsigned seatPictureMask() const;
    /**
     * @brief Updates configured names.
     * @param names Names supplied by the caller.
     * @return The value or result described by this operation.
     */
    bool setConfiguredNames(const QJsonObject &names);
    /**
     * @brief Performs configure automatic startup for attendant controller.
     * @param mode Requested controller or display mode.
     */
    void configureAutomaticStartup(int mode);
    /**
     * @brief Performs configure startup read for attendant controller.
     * @param helper Helper supplied by the caller.
     * @param cache Cache supplied by the caller.
     * @param fingerprint Fingerprint supplied by the caller.
     */
    void configureStartupRead(const QString &helper, const QString &cache,
                              const QString &fingerprint);
    /**
     * @brief Returns input x for this attendant controller.
     * @return The value or result described by this operation.
     */
    int inputX() const;
    /**
     * @brief Returns input y for this attendant controller.
     * @return The value or result described by this operation.
     */
    int inputY() const;
    /**
     * @brief Returns output x for this attendant controller.
     * @return The value or result described by this operation.
     */
    int outputX() const;
    /**
     * @brief Returns output y for this attendant controller.
     * @return The value or result described by this operation.
     */
    int outputY() const;
    /**
     * @brief Returns input limit for this attendant controller.
     * @return The value or result described by this operation.
     */
    int inputLimit() const;
    /**
     * @brief Returns battery percent for this attendant controller.
     * @return The value or result described by this operation.
     */
    int batteryPercent() const;
    /**
     * @brief Reports whether interface.
     * @return The value or result described by this operation.
     */
    QString canInterface() const;
    /**
     * @brief Updates can interface.
     * @param name Display, object or resource name.
     */
    void setCanInterface(const QString &name);
    /**
     * @brief Reports whether connected.
     * @return The value or result described by this operation.
     */
    bool canConnected() const;
    /**
     * @brief Reports whether count.
     * @return The value or result described by this operation.
     */
    QString canCount() const;
    /**
     * @brief Reports whether tx allowed.
     * @return The value or result described by this operation.
     */
    bool canTxAllowed() const;
    /**
     * @brief Reports whether tx connected.
     * @return The value or result described by this operation.
     */
    bool canTxConnected() const;
    /**
     * @brief Reports whether tx count.
     * @return The value or result described by this operation.
     */
    QString canTxCount() const;
    /**
     * @brief Performs block live enrollment for attendant controller.
     */
    void blockLiveEnrollment();
    /**
     * @brief Updates enrollment profile.
     * @param profile Profile index.
     * @return The value or result described by this operation.
     */
    bool setEnrollmentProfile(const QJsonObject &profile);
    /**
     * @brief Requests initial enrollment.
     */
    void requestInitialEnrollment();
    /**
     * @brief Updates module identity.
     * @param identity Identity supplied by the caller.
     */
    void setModuleIdentity(const QByteArray &identity);
    /**
     * @brief Updates registration only.
     * @param enabled Enabled supplied by the caller.
     */
    void setRegistrationOnly(bool enabled);
    /**
     * @brief Performs allow can tx for attendant controller.
     * @param allowed Allowed supplied by the caller.
     */
    void allowCanTx(bool allowed);
    /**
     * @brief Starts can tx.
     */
    Q_INVOKABLE void startCanTx();
    /**
     * @brief Stops can tx.
     */
    Q_INVOKABLE void stopCanTx();
    /**
     * @brief Updates axes.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    Q_INVOKABLE void setAxes(double x, double y);
    /**
     * @brief Toggles bench enable.
     */
    Q_INVOKABLE void toggleBenchEnable();
    /**
     * @brief Toggles driving control.
     */
    Q_INVOKABLE void toggleDrivingControl();
    /**
     * @brief Advances profile.
     */
    Q_INVOKABLE void nextProfile();
    /**
     * @brief Advances speed.
     */
    Q_INVOKABLE void nextSpeed();
    /**
     * @brief Updates hold.
     * @param held Held supplied by the caller.
     */
    Q_INVOKABLE void setHold(bool held);
    /**
     * @brief Requests control.
     */
    Q_INVOKABLE void requestControl();
    /**
     * @brief Updates power.
     * @param on On supplied by the caller.
     */
    Q_INVOKABLE void setPower(bool on);
    /**
     * @brief Updates input limit.
     * @param percent Requested speed percentage within the supported bounds.
     */
    Q_INVOKABLE void setInputLimit(int percent);
    /**
     * @brief Clears active input and requires the appropriate neutral or release barrier.
     */
    Q_INVOKABLE void stop();
    /**
     * @brief Returns the observe can value.
     */
    Q_INVOKABLE void observeCan();
    /**
     * @brief Stops can observation.
     */
    Q_INVOKABLE void stopCanObservation();
    /**
     * @brief Returns the choose language value.
     * @param language Language supplied by the caller.
     */
    Q_INVOKABLE void chooseLanguage(const QString &language);
    /**
     * @brief Performs register on data frame for attendant controller.
     */
    void registerOnDataFrame();
    /**
     * @brief Updates application active.
     * @param active Active supplied by the caller.
     */
    void setApplicationActive(bool active);
    /**
     * @brief Requests close.
     * @return True when the window may close; otherwise wait for confirmed return.
     */
    Q_INVOKABLE bool requestClose();
    /**
     * @brief Performs system power off requested for attendant controller.
     */
    void systemPowerOffRequested();
    /**
     * @brief Returns the shutdown value.
     */
    Q_INVOKABLE void shutdown();
  signals:
    /**
     * @brief Performs changed for attendant controller.
     */
    void changed();
    /**
     * @brief Performs language requested for attendant controller.
     * @param language Language supplied by the caller.
     */
    void languageRequested(QString language);
    /**
     * @brief Closes ready.
     */
    void closeReady();

  private:
    /**
     * @brief Interface retained by this instance.
     */
    QString interface_ = "can0", detail_ /**< @brief Detail value or retained state. */;
    /**
     * @brief Active retained by this instance.
     */
    bool active_ = true;
    /**
     * @brief Remote input active retained by this instance.
     */
    bool remoteInputActive_ = false;
    /**
     * @brief Remote return requested retained by this instance.
     */
    bool remoteReturnRequested_ = false;
    /**
     * @brief Applies axes.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void applyAxes(double x, double y);
    /**
     * @brief Updates battery display.
     */
    void updateBatteryDisplay();
    /**
     * @brief Battery retained by this instance.
     */
    BatteryStatus battery_;
    /**
     * @brief Battery percent retained by this instance.
     */
    int batteryPercent_ = -1;
    /**
     * @brief Automatic startup pending retained by this instance.
     */
    bool automaticStartupPending_ = false;
    /**
     * @brief Startup mode retained by this instance.
     */
    int startupMode_ = 1;
    /**
     * @brief Control suspended retained by this instance.
     */
    bool controlSuspended_ = false;
    /**
     * @brief Suspend return confirmed retained by this instance.
     */
    bool suspendReturnConfirmed_ = true;
    /**
     * @brief Simulated serial retained by this instance.
     */
    const QString simulatedSerial_;
    /**
     * @brief Desired retained by this instance.
     */
    Input desired_;

    /**
     * @brief Engine retained by this instance.
     */
    AttendantState engine_;

    /**
     * @brief Observer retained by this instance.
     */
    CanObserver observer_;
    /**
     * @brief Transmitter retained by this instance.
     */
    CanTransmitter transmitter_;
    /**
     * @brief Tx allowed retained by this instance.
     */
    bool txAllowed_ = false;
    /**
     * @brief Live enrollment blocked retained by this instance.
     */
    bool liveEnrollmentBlocked_ = false;
    /**
     * @brief Registration only retained by this instance.
     */
    bool registrationOnly_ = false;
    /**
     * @brief Return failed retained by this instance.
     */
    bool returnFailed_ = false,
         controlFailed_ /**< @brief Control failed value or retained state. */ = false;
    /**
     * @brief Input dirty retained by this instance.
     */
    bool inputDirty_ = false, powerDown_ /**< @brief Power down value or retained state. */ = false,
         closing_ /**< @brief Closing value or retained state. */ = false,
         observing_ /**< @brief Observing value or retained state. */ = false;
    /**
     * @brief Observer was connected retained by this instance.
     */
    bool observerWasConnected_ = false;
    /**
     * @brief Close return confirmed retained by this instance.
     */
    bool closeReturnConfirmed_ = false;
    /**
     * @brief Last observer check retained by this instance.
     */
    qint64 lastObserverCheck_ = 0,
           lastObserverRetry_ /**< @brief Last observer retry value or retained state. */ = 0;
    /**
     * @brief Close deadline retained by this instance.
     */
    qint64 closeDeadline_ = 0;
    /**
     * @brief Automatic enable retained by this instance.
     */
    bool automaticEnable_ = false;
    /**
     * @brief Simulated mode retained by this instance.
     */
    int simulatedMode_ = 0;
    /**
     * @brief Simulated seat axis retained by this instance.
     */
    SeatAxis simulatedSeatAxis_ = SeatAxis::Lift;
    /**
     * @brief Simulated seat revision retained by this instance.
     */
    quint64 simulatedSeatRevision_ = 0;
    /**
     * @brief Seating retained by this instance.
     */
    SeatingSelection seating_;
    /**
     * @brief Configuration retained by this instance.
     */
    ConfigurationRead configuration_{this};
    /**
     * @brief Names retained by this instance.
     */
    ConfiguredNames names_;
    /**
     * @brief Configuration required retained by this instance.
     */
    bool configurationRequired_ = false,
         configurationReady_ /**< @brief Configuration ready value or retained state. */ = false,
         configurationAttempted_ /**< @brief Configuration attempted value or retained state. */ =
             false,
         configurationFailed_ /**< @brief Configuration failed value or retained state. */ = false;
    /**
     * @brief Performs enable when centered for attendant controller.
     */
    void enableWhenCentered();
    /**
     * @brief Can control retained by this instance.
     */
    CanControl canControl_;
    /**
     * @brief Startup retained by this instance.
     */
    StartupConfig startup_;
    /**
     * @brief Readiness retained by this instance.
     */
    StartupReady readiness_;
    /**
     * @brief Enrollment retained by this instance.
     */
    ModuleEnrollment enrollment_;
    /**
     * @brief Resume retained by this instance.
     */
    RegisteredResume resume_;
    /**
     * @brief Returns module ready for this attendant controller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool moduleReady() const;
    /**
     * @brief Module identity retained by this instance.
     */
    QByteArray moduleIdentity_;
    /**
     * @brief Last controller frame retained by this instance.
     */
    qint64 lastControllerFrame_ = -1;
    /**
     * @brief Sends frames.
     * @param frames Frames supplied by the caller.
     */
    void sendFrames(const QStringList &frames);
    /**
     * @brief Performs receive frame for attendant controller.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     */
    void receiveFrame(quint32 id, const QByteArray &data);
    /**
     * @brief Clock retained by this instance.
     */
    QElapsedTimer clock_;
    /**
     * @brief Timer retained by this instance.
     */
    QTimer timer_;
    /**
     * @brief Returns effective for this attendant controller.
     * @return The effective result.
     */
    const State &effective() const;
    /**
     * @brief Returns the advance request value.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool advanceRequest();
    /**
     * @brief Performs pulse for attendant controller.
     */
    void pulse();
};
} // namespace attendant
