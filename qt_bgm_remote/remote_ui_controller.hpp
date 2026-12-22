#pragma once
#include "bgm_ui_controller.hpp"
#include "remote_client.hpp"
#include <QTimer>

namespace attendant {
class RemoteUiController final : public BgmUiController {
    Q_OBJECT
public:
    explicit RemoteUiController(RemoteClient *client);
    RemoteClient *client() const { return client_; }
    bool isRemoteClient() const override { return true; }
    bool attendantControl() const override { return client_->ready() && (state().flags&ble::Remote); }
    int batteryPercent() const override;
    int batteryFlashBars() const override { return telemetry().value("battery_flash_bars").toInt(0); }
    bool batteryAlarm() const override { return telemetry().value("battery_alarm").toBool(); }
    QString canCount() const override { return {}; }
    QString canInterface() const override { return QStringLiteral("BLE"); }
    bool canTxAllowed() const override { return true; }
    QString canTxCount() const override { return {}; }
    QString configuredAxisName() const override { return names().value("axis").toString(); }
    QString configuredModeName() const override { return names().value("mode").toString(); }
    QString configuredProfileName() const override { return names().value("profile").toString(); }
    bool canResumeControl() const override { return client_->ready()&&(state().flags&ble::CanResume); }
    bool suspensionComplete() const override { return controlSuspended()&&!(state().flags&(ble::Owned|ble::Remote)); }
    bool controlSuspended() const override { return state().flags&ble::Suspended; }
    bool controlsEnabled() const override;
    QString detail() const override { return client_->ready()?names().value("detail").toString():client_->message(); }
    rnet::qt::RnetDistanceValue drivingDistance() const override;
    std::optional<double> drivingSpeed(double) const override;
    void endRemoteInput() override { action(ble::Operation::Return); }
    int inputLimit() const override { return state().speed; }
    int inputX() const override { return state().x; }
    int inputY() const override { return state().y; }
    bool invokeButtonFunction(int function) override;
    bool legrestDownVisible() const override { return names().value("legrest_down_visible").toBool(true); }
    int modeNumber() const override { return state().mode; }
    void nextProfile() override { action(ble::Operation::Mode); }
    void nextSpeed() override { action(ble::Operation::Speed); }
    int outputX() const override { return state().x; }
    int outputY() const override { return state().y; }
    int profile() const override { return 8; }
    // In this view the BLE session is the local operator, not a competing input.
    bool remoteInputActive() const override { return false; }
    bool requestClose() override;
    QJsonObject seatAvailabilityMap() const override { return names().value("axis_enabled").toObject(); }
    SeatAxis seatAxis() const override { return seatAxisFromCode(state().axis); }
    QJsonObject seatDisplayMap() const override { return names().value("axis_displays").toObject(); }
    unsigned seatPictureMask() const override;
    quint64 seatSelectionRevision() const override { return state().revision; }
    void setApplicationActive(bool active) override;
    void setAxes(double x,double y) override { client_->setAxes(x,y); }
    void setControlSuspended(bool suspended) override { action(suspended?ble::Operation::Pause:ble::Operation::Resume); }
    QJsonObject softkeyConfiguration() const override { return names().value("softkeys").toObject(); }
    bool speedRestricted() const override { return telemetry().value("speed_restricted").toBool(); }
    QString statusText() const override;
    void stepSpeed(int direction) override;
    void toggleDrivingControl() override { action(attendantControl()?ble::Operation::Return:ble::Operation::Take); }
    bool usesIcsSeating() const override { return names().value("seating_family").toString()=="ics"; }
private:
    RemoteClient *client_;
    QTimer heartbeat_,closeTimer_;
    quint32 generation_=0;
    bool closing_=false,active_=false;
    const ble::Status &state() const { return client_->state(); }
    QJsonObject names() const { return client_->names(); }
    QJsonObject telemetry() const;
    void action(ble::Operation operation,int value=0);
};
}
