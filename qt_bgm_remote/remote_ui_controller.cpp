#include "remote_ui_controller.hpp"
#include <QCoreApplication>
#include <QGuiApplication>
#include <algorithm>
#include <cmath>
namespace attendant {
RemoteUiController::RemoteUiController(RemoteClient *client):client_(client) {
    connect(client_,&RemoteClient::changed,this,[this]{
        if(generation_!=state().generation) {
            generation_=state().generation;emit inputResetRequested();
        }
        emit changed();
        if(closing_&&!(state().flags&(ble::Owned|ble::Remote))) {closeTimer_.stop();emit closeReady();}
    });
    // Keep neutral input fresh while the shared view is idle.
    heartbeat_.setInterval(50);
    connect(&heartbeat_,&QTimer::timeout,this,[this]{
        client_->keepInputAlive();
        emit changed();
    });
    heartbeat_.start();
    closeTimer_.setSingleShot(true);closeTimer_.setInterval(1000);
    connect(&closeTimer_,&QTimer::timeout,this,[this]{client_->disconnectDevice();emit closeReady();});
}
QJsonObject RemoteUiController::telemetry() const {
    return client_->metadataFresh()?names().value("telemetry").toObject():QJsonObject();
}
int RemoteUiController::batteryPercent() const {return telemetry().value("battery_percent").toInt(-1);}
bool RemoteUiController::controlsEnabled() const {
    if(!active_||closing_||!client_->ready()||!(state().flags&ble::Enabled))return false;
    if(!(state().flags&ble::Owned))return true;
    return (state().flags&(ble::Owned|ble::Remote|ble::Held))==(ble::Owned|ble::Remote|ble::Held);
}
rnet::qt::RnetDistanceValue RemoteUiController::drivingDistance() const {
    const auto value=telemetry();
    if(!value.value("distance_valid").toBool())return {};
    const auto trip=value.value("trip_metres").toDouble(-1),total=value.value("total_metres").toDouble(-1);
    if(trip<0||total<0||trip>0xffffffffu||total>0xffffffffu)return {};
    return {quint32(total),quint32(trip),true};
}
std::optional<double> RemoteUiController::drivingSpeed(double) const {
    const auto speed=telemetry().value("speed_kmh");
    if(!speed.isDouble()||!std::isfinite(speed.toDouble())||speed.toDouble()<0)return {};
    return speed.toDouble();
}
unsigned RemoteUiController::seatPictureMask() const {
    if(names().value("axis_picture_code").toInt(-1)!=state().axis||
       names().value("axis_picture_revision").toInt(-1)!=state().revision)return 0;
    return unsigned(names().value("axis_picture").toInt(0));
}
QString RemoteUiController::statusText() const {
    return client_->ready()?names().value("status").toString():client_->message();
}
void RemoteUiController::action(ble::Operation operation,int value) {
    client_->setAxes(0,0);client_->action(operation,value);
}
void RemoteUiController::stepSpeed(int direction) {
    if(!controlsEnabled()||!attendantControl()||(direction!=1&&direction!=-1))return;
    const int step=softkeyConfiguration().value("speed_step").toInt(20);
    action(ble::Operation::SetSpeed,std::clamp(inputLimit()+direction*std::clamp(step,1,100),0,100));
}
bool RemoteUiController::invokeButtonFunction(int function) {
    if(!controlsEnabled()||!attendantControl()||!names().value("remote_functions").toBool())return false;
    action(ble::Operation::ButtonFunction,function);return true;
}
void RemoteUiController::setApplicationActive(bool active) {
    active_=active;client_->setAxes(0,0);
    client_->setForeground(QGuiApplication::applicationState()!=Qt::ApplicationHidden&&QGuiApplication::applicationState()!=Qt::ApplicationSuspended);
    emit changed();
}
bool RemoteUiController::requestClose() {
    if(closing_)return !(state().flags&(ble::Owned|ble::Remote));
    client_->setAxes(0,0);
    if(!client_->ready()||!(state().flags&ble::Remote)){client_->disconnectDevice();return true;}
    closing_=true;action(ble::Operation::Return);closeTimer_.start();return false;
}
}
