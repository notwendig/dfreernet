#pragma once
#include "attendant_state.hpp"
#include "bgm_ui_controller.hpp"

#include "can_observer.hpp"
#include "can_transmitter.hpp"
#include "can_control.hpp"
#include "startup_config.hpp"
#include "startup_ready.hpp"
#include "module_enrollment.hpp"
#include "registered_resume.hpp"
#include "seating_selection.hpp"
#include "configured_names.hpp"
#include "configuration_read.hpp"
#include "battery_status.hpp"
#include "driving_telemetry.hpp"
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QString>
namespace attendant {
class AttendantController : public BgmUiController {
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
    explicit AttendantController(QObject *parent=nullptr);
    ~AttendantController() override;
    QString benchSerial() const { return txAllowed_ ? (moduleReady() ? QString::fromLatin1(moduleIdentity_.toHex()) : QString()) : (engine_.state().linked ? simulatedSerial_ : QString()); }
    QString statusText() const;
    QString detail() const{return detail_;}
    bool powered() const{return effective().power;}
    bool attendantControl() const{return effective().attendant;}
    bool held() const{return effective().held;}
    bool remoteControlsAvailable() const{return (!configurationRequired_||configurationReady_)&&!controlSuspended_&&!closing_&&!powerDown_&&!registrationOnly_&&!liveEnrollmentBlocked_&&effective().linked&&(!txAllowed_||(moduleReady()&&!canControl_.pending()));}
    bool controlsEnabled() const{return remoteControlsAvailable()&&(active_||remoteInputActive_);}
    bool remoteInputActive() const{return remoteInputActive_;}
    bool beginRemoteInput();
    void endRemoteInput();
    void requestRemoteReturn();
    bool releaseRemoteInput();
    void setRemoteAxes(double x,double y);
    void setRemoteSpeed(int percent);
    bool invokeRemoteButtonFunction(int function);
    bool controlSuspended() const{return controlSuspended_;}
    bool canResumeControl() const{return !closing_&&(!controlSuspended_||suspendReturnConfirmed_)&&(!txAllowed_||(!canControl_.pending()&&!canControl_.owned()));}
    bool suspensionComplete() const{return controlSuspended_&&suspendReturnConfirmed_;}
    Q_INVOKABLE void setControlSuspended(bool suspended);
    int profile() const { return 8; }
    int modeNumber() const { return txAllowed_ ? canControl_.mode() + 1 : simulatedMode_ + 1; }
    SeatAxis seatAxis() const {return txAllowed_?seating_.axis():simulatedSeatAxis_;}
    quint64 seatSelectionRevision() const {return txAllowed_?seating_.revision():simulatedSeatRevision_;}
    QString configuredModeName() const {return names_.mode(modeNumber());}
    QString configuredProfileName() const {return names_.profile(profile());}
    QString configuredAxisName() const {return names_.axis(seatAxisCode(seatAxis()));}
    QJsonObject seatDisplayMap() const;
    QJsonObject seatAvailabilityMap() const;
    bool usesIcsSeating() const {return names_.ics();}
    QJsonObject softkeyConfiguration() const;
    static bool supportsButtonFunction(int function);
    bool invokeButtonFunction(int function);
    void stepSpeed(int direction);
    unsigned seatPictureMask() const;
    bool legrestDownVisible() const {return !txAllowed_||!names_.ics()||seating_.legrestDownVisible();}
    bool setConfiguredNames(const QJsonObject &names);
    void configureAutomaticStartup(int mode);
    void configureStartupRead(const QString &helper,const QString &cache,const QString &fingerprint);
    int inputX() const{return desired_.x;}
    int inputY() const{return desired_.y;}
    int outputX() const{return effective().x;}
    int outputY() const{return effective().y;}
    int inputLimit() const{return desired_.limit;}
    int batteryPercent() const{return batteryPercent_;}
    int batteryFlashBars() const{return names_.batteryFlashBars();}
    bool batteryAlarm() const{return names_.batteryAlarm();}
    rnet::qt::RnetDistanceValue drivingDistance() const { return drivingTelemetry_.current(clock_.elapsed()); }
    std::optional<double> drivingSpeed(double kmhPerCount) const {
        return drivingTelemetry_.speedKmh(clock_.elapsed(),kmhPerCount);
    }
    bool speedRestricted() const { return drivingTelemetry_.speedRestricted(clock_.elapsed()); }
    QString canInterface() const{return interface_;}
    void setCanInterface(const QString &name);
    bool canConnected() const{return observer_.connected();}
    QString canCount() const{return QString::number(observer_.count());}
    bool canTxAllowed() const {return txAllowed_;}
    bool canTxConnected() const {return transmitter_.connected();}
    QString canTxCount() const {return QString::number(transmitter_.count());}
    void blockLiveEnrollment();
    bool setEnrollmentProfile(const QJsonObject &profile);
    void requestInitialEnrollment() { enrollment_.requestInitialEnrollment(); }
    void setModuleIdentity(const QByteArray &identity) { if (identity.size() == 8) moduleIdentity_ = identity; }
    void setRegistrationOnly(bool enabled) { registrationOnly_ = enabled; }
    void allowCanTx(bool allowed) {txAllowed_=allowed;}
    Q_INVOKABLE void startCanTx();
    Q_INVOKABLE void stopCanTx();
    Q_INVOKABLE void setAxes(double x,double y);
    Q_INVOKABLE void toggleBenchEnable();
    Q_INVOKABLE void toggleDrivingControl();
    Q_INVOKABLE void nextProfile();
    Q_INVOKABLE void nextSpeed();
    Q_INVOKABLE void setHold(bool held);
    Q_INVOKABLE void requestControl();
    Q_INVOKABLE void setPower(bool on);
    Q_INVOKABLE void setInputLimit(int percent);
    Q_INVOKABLE void stop();
    Q_INVOKABLE void observeCan();
    Q_INVOKABLE void stopCanObservation();
    Q_INVOKABLE void chooseLanguage(const QString &language){emit languageRequested(language);}
    void registerOnDataFrame();
    void setApplicationActive(bool active);
    Q_INVOKABLE bool requestClose();
    void systemPowerOffRequested();
    Q_INVOKABLE void shutdown();
signals:
    void languageRequested(QString language);
private:
    QString interface_="can0",detail_;
    bool active_=true;
    bool remoteInputActive_=false;
    bool remoteReturnRequested_=false;
    void applyAxes(double x,double y);
    void updateBatteryDisplay();
    BatteryStatus battery_;
    int batteryPercent_=-1;
    DrivingTelemetry drivingTelemetry_;
    bool automaticStartupPending_=false;
    int startupMode_=1;
    bool controlSuspended_=false;
    bool suspendReturnConfirmed_=true;
    const QString simulatedSerial_;
    Input desired_;

    AttendantState engine_;

    CanObserver observer_;
    CanTransmitter transmitter_;
    bool txAllowed_=false;
    bool liveEnrollmentBlocked_=false;
    bool registrationOnly_=false;
    bool returnFailed_=false, controlFailed_=false;
    bool inputDirty_=false, powerDown_=false, closing_=false, observing_=false;
    bool closeReturnConfirmed_=false;
    qint64 lastObserverCheck_=0, lastObserverRetry_=0;
    qint64 closeDeadline_=0;
    bool automaticEnable_=false;
    int simulatedMode_=0;
    SeatAxis simulatedSeatAxis_=SeatAxis::Lift;
    quint64 simulatedSeatRevision_=0;
    SeatingSelection seating_;
    ConfigurationRead configuration_{this};
    ConfiguredNames names_;
    bool configurationRequired_=false,configurationReady_=false,configurationAttempted_=false,configurationFailed_=false;
    void enableWhenCentered();
    CanControl canControl_;
    StartupConfig startup_;
    StartupReady readiness_;
    ModuleEnrollment enrollment_;
    RegisteredResume resume_;
    bool moduleReady() const {return enrollment_.error().isEmpty() && (resume_.ready() || (readiness_.ready()&&enrollment_.complete()&&startup_.state()==StartupConfig::State::Ready));}
    QByteArray moduleIdentity_;
    qint64 lastControllerFrame_ = -1;
    void sendFrames(const QStringList &frames);
    void resetCanSession(bool connectionLost);
    void receiveFrame(quint32 id, const QByteArray &data);
    QElapsedTimer clock_;
    QTimer timer_;
    const State &effective() const{return engine_.state();}
    bool advanceRequest();
    void pulse();

};
}
