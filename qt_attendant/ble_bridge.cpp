#include "ble_bridge.hpp"
#include "attendant_controller.hpp"
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QJsonArray>
namespace attendant {
BleBridge::BleBridge(AttendantController *controller,const QByteArray &key,QObject *parent)
    :QObject(parent),controller_(controller),session_(key) {
    clock_.start();connect(controller_,&AttendantController::changed,this,&BleBridge::update);
    timer_.setInterval(50);timer_.setTimerType(Qt::PreciseTimer);connect(&timer_,&QTimer::timeout,this,&BleBridge::tick);timer_.start();update();
}
QByteArray BleBridge::connected(){
    if(connected_)return challenge_;
    disconnected();connected_=true;challenge_=session_.connect(clock_.elapsed());emit statusChanged(status());return challenge_;
}
void BleBridge::disconnected(){
    connected_=false;challenge_.clear();session_.disconnect();lastAxes_=-1;returnRequested_=false;
    controller_->endRemoteInput();++generation_;emit statusChanged(status());
}
bool BleBridge::authenticate(const QByteArray &tag){const bool ok=session_.authenticate(tag,clock_.elapsed());emit statusChanged(status());if(ok)emit metadataChanged(metadata());return ok;}
bool BleBridge::command(const QByteArray &data){
    if(!connected_)return false;
    const auto request=session_.accept(data,quint32(clock_.elapsed()),generation_);if(!request)return false;
    using ble::Operation;
    switch(request->operation) {
    case Operation::Take:
        if(!controller_->attendantControl()&&controller_->remoteControlsAvailable()&&controller_->beginRemoteInput()) {returnRequested_=false;lastAxes_=clock_.elapsed();controller_->setRemoteAxes(0,0);controller_->toggleDrivingControl();}break;
    case Operation::Return:
        if(controller_->remoteInputActive()) {
            returnRequested_=true;controller_->requestRemoteReturn();
        }break;
    case Operation::Axes:
        if(controller_->remoteInputActive()) {lastAxes_=clock_.elapsed();controller_->setRemoteAxes(returnRequested_?0:request->x,returnRequested_?0:request->y);}break;
    case Operation::Mode:
    case Operation::Speed:
        if(controller_->remoteInputActive()&&controller_->attendantControl()&&!returnRequested_) {
            controller_->setRemoteAxes(0,0);
            if(request->operation==Operation::Mode)controller_->nextProfile();else controller_->nextSpeed();
        }break;
    case Operation::SetSpeed:controller_->setRemoteSpeed(request->speed);break;
    case Operation::Pause:
        controller_->endRemoteInput();controller_->setControlSuspended(true);break;
    case Operation::Resume:
        if(!controller_->attendantControl())controller_->setControlSuspended(false);
        break;
    case Operation::Metadata:emit metadataChanged(metadata());lastMetadataSent_=clock_.elapsed();break;
    case Operation::ButtonFunction:
        if(!returnRequested_)controller_->invokeRemoteButtonFunction(request->speed);
        break;
    }
    tick();return true;
}
void BleBridge::tick(){
    if(controller_->remoteInputActive()) {
        if(!session_.authenticated()||lastAxes_<0||clock_.elapsed()-lastAxes_>250)controller_->endRemoteInput();
        else if(returnRequested_&&controller_->releaseRemoteInput())returnRequested_=false;
    }
    if(connected_)emit statusChanged(status());
    if(connected_&&session_.authenticated()&&clock_.elapsed()-lastMetadataSent_>=2000) {
        lastMetadataSent_=clock_.elapsed();metadata_=metadata();emit metadataChanged(metadata_);
    }
}
void BleBridge::update(){
    const auto signature=QByteArray::number(controller_->modeNumber())+':'+QByteArray::number(controller_->remoteInputActive())+':'+QByteArray::number(controller_->controlSuspended())+':'+QByteArray::number(controller_->powered());
    if(signature!=signature_){signature_=signature;++generation_;}
    // Display metadata is sent on a bounded cadence so fragments can complete.
}
QByteArray BleBridge::status() const {
    ble::Status state;
    if(controller_->powered())state.flags|=ble::Powered;
    if(controller_->remoteControlsAvailable())state.flags|=ble::Enabled;
    if(controller_->attendantControl())state.flags|=ble::Owned;
    if(controller_->held())state.flags|=ble::Held;
    if(controller_->controlSuspended())state.flags|=ble::Suspended;
    if(controller_->remoteInputActive())state.flags|=ble::Remote;
    if(session_.authenticated())state.flags|=ble::Authenticated;
    if(controller_->canResumeControl())state.flags|=ble::CanResume;
    state.mode=controller_->modeNumber();state.speed=controller_->inputLimit();state.axis=seatAxisCode(controller_->seatAxis());
    state.revision=quint8(controller_->seatSelectionRevision());state.x=controller_->outputX();state.y=controller_->outputY();
    state.tick=quint32(clock_.elapsed());state.generation=generation_;state.ack=session_.acknowledged();return ble::encode(state);
}
QByteArray BleBridge::metadata() const {
    const auto distance=controller_->drivingDistance();
    const double scale=QSettings().value("bgm/canSpeedKmhPerCount").toDouble();
    const auto speed=controller_->drivingSpeed(scale);
    const QJsonObject telemetry{{"battery_percent",controller_->batteryPercent()},
        {"battery_flash_bars",controller_->batteryFlashBars()},{"battery_alarm",controller_->batteryAlarm()},
        {"speed_kmh",speed?QJsonValue(*speed):QJsonValue(QJsonValue::Null)},
        {"speed_restricted",controller_->speedRestricted()},{"distance_valid",distance.valid},
        {"trip_metres",double(distance.tripMetres)},{"total_metres",double(distance.totalMetres)}};
    auto softkeys=controller_->softkeyConfiguration();
    const auto mode=QString::number(controller_->modeNumber()-1);
    const auto current=softkeys.value("modes").toObject().value(mode);
    softkeys.insert("modes",QJsonObject{{mode,current}});
    return QJsonDocument(QJsonObject{{"remote_functions",true},{"softkeys",softkeys},{"telemetry",telemetry},{"legrest_down_visible",controller_->legrestDownVisible()},{"profile",controller_->configuredProfileName().left(80)},{"mode",controller_->configuredModeName().left(80)},
        {"axis",controller_->configuredAxisName().left(80)},{"axis_displays",controller_->seatDisplayMap()},
        {"seating_family",controller_->usesIcsSeating()?"ics":"other"},{"axis_enabled",controller_->seatAvailabilityMap()},
        {"axis_picture",int(controller_->seatPictureMask())},{"axis_picture_code",int(seatAxisCode(controller_->seatAxis()))},
        {"axis_picture_revision",int(controller_->seatSelectionRevision()&255)},
        {"status",controller_->statusText().left(160)},{"detail",controller_->detail().left(300)}}).toJson(QJsonDocument::Compact);
}
}
