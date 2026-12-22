/**
 * @file BleBridge.cpp
 * @brief Adapter connecting authenticated ble operations to the linux bgm controller.
 */
#include "BleBridge.h"
#include "AttendantController.h"
#include "ble/Command.h"
#include "ble/Reassembly.h"
#include "ble/Status.h"
#include <QJsonDocument>
#include <QJsonObject>

namespace attendant {
BleBridge::BleBridge(AttendantController *controller, const QByteArray &key, QObject *parent)
    : QObject(parent), controller_(controller), session_(key) {
    clock_.start();
    connect(controller_, &AttendantController::changed, this, &BleBridge::update);
    timer_.setInterval(50);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &BleBridge::tick);
    timer_.start();
    update();
}

QByteArray BleBridge::connected() {
    if (connected_)
        return challenge_;
    disconnected();
    connected_ = true;
    challenge_ = session_.connect(clock_.elapsed());
    emit statusChanged(status());
    return challenge_;
}

void BleBridge::disconnected() {
    connected_ = false;
    challenge_.clear();
    session_.disconnect();
    lastAxes_ = -1;
    returnRequested_ = false;
    controller_->endRemoteInput();
    ++generation_;
    emit statusChanged(status());
}

bool BleBridge::authenticate(const QByteArray &tag) {
    const bool ok = session_.authenticate(tag, clock_.elapsed());
    emit statusChanged(status());
    if (ok)
        emit metadataChanged(metadata());
    return ok;
}

bool BleBridge::command(const QByteArray &data) {
    if (!connected_)
        return false;
    const auto request = session_.accept(data, quint32(clock_.elapsed()), generation_);
    if (!request)
        return false;
    using ble::Operation;
    switch (request->operation) {
    case Operation::Take:
        if (!controller_->attendantControl() && controller_->remoteControlsAvailable() &&
            controller_->beginRemoteInput()) {
            returnRequested_ = false;
            lastAxes_ = clock_.elapsed();
            controller_->setRemoteAxes(0, 0);
            controller_->toggleDrivingControl();
        }
        break;
    case Operation::Return:
        if (controller_->remoteInputActive()) {
            returnRequested_ = true;
            controller_->requestRemoteReturn();
        }
        break;
    case Operation::Axes:
        if (controller_->remoteInputActive()) {
            lastAxes_ = clock_.elapsed();
            controller_->setRemoteAxes(returnRequested_ ? 0 : request->x,
                                       returnRequested_ ? 0 : request->y);
        }
        break;
    case Operation::Mode:
    case Operation::Speed:
        if (controller_->remoteInputActive() && controller_->attendantControl() &&
            !returnRequested_) {
            controller_->setRemoteAxes(0, 0);
            if (request->operation == Operation::Mode)
                controller_->nextProfile();
            else
                controller_->nextSpeed();
        }
        break;
    case Operation::SetSpeed:
        controller_->setRemoteSpeed(request->speed);
        break;
    case Operation::Pause:
        controller_->endRemoteInput();
        controller_->setControlSuspended(true);
        break;
    case Operation::Resume:
        if (!controller_->attendantControl())
            controller_->setControlSuspended(false);
        break;
    case Operation::Metadata:
        emit metadataChanged(metadata());
        break;
    }
    tick();
    return true;
}

void BleBridge::tick() {
    if (controller_->remoteInputActive()) {
        if (!session_.authenticated() || lastAxes_ < 0 || clock_.elapsed() - lastAxes_ > 250)
            controller_->endRemoteInput();
        else if (returnRequested_ && controller_->releaseRemoteInput())
            returnRequested_ = false;
    }
    if (connected_)
        emit statusChanged(status());
}

void BleBridge::update() {
    const auto signature = QByteArray::number(controller_->modeNumber()) + ':' +
                           QByteArray::number(controller_->remoteInputActive()) + ':' +
                           QByteArray::number(controller_->controlSuspended()) + ':' +
                           QByteArray::number(controller_->powered());
    if (signature != signature_) {
        signature_ = signature;
        ++generation_;
    }
    const auto names = metadata();
    if (names != metadata_) {
        metadata_ = names;
        if (connected_ && session_.authenticated())
            emit metadataChanged(names);
    }
}

QByteArray BleBridge::status() const {
    ble::Status state;
    if (controller_->powered())
        state.flags |= ble::Powered;
    if (controller_->remoteControlsAvailable())
        state.flags |= ble::Enabled;
    if (controller_->attendantControl())
        state.flags |= ble::Owned;
    if (controller_->held())
        state.flags |= ble::Held;
    if (controller_->controlSuspended())
        state.flags |= ble::Suspended;
    if (controller_->remoteInputActive())
        state.flags |= ble::Remote;
    if (session_.authenticated())
        state.flags |= ble::Authenticated;
    if (controller_->canResumeControl())
        state.flags |= ble::CanResume;
    state.mode = controller_->modeNumber();
    state.speed = controller_->inputLimit();
    state.axis = seatAxisCode(controller_->seatAxis());
    state.revision = quint8(controller_->seatSelectionRevision());
    state.x = controller_->outputX();
    state.y = controller_->outputY();
    state.tick = quint32(clock_.elapsed());
    state.generation = generation_;
    state.ack = session_.acknowledged();
    return ble::encode(state);
}

QByteArray BleBridge::metadata() const {
    return QJsonDocument(
               QJsonObject{
                   {"profile", controller_->configuredProfileName().left(80)},
                   {"mode", controller_->configuredModeName().left(80)},
                   {"axis", controller_->configuredAxisName().left(80)},
                   {"axis_displays", controller_->seatDisplayMap()},
                   {"seating_family", controller_->usesIcsSeating() ? "ics" : "other"},
                   {"axis_enabled", controller_->seatAvailabilityMap()},
                   {"axis_picture", int(controller_->seatPictureMask())},
                   {"axis_picture_code", int(seatAxisCode(controller_->seatAxis()))},
                   {"axis_picture_revision", int(controller_->seatSelectionRevision() & 255)},
                   {"status", controller_->statusText().left(160)},
                   {"detail", controller_->detail().left(300)}})
        .toJson(QJsonDocument::Compact);
}
} // namespace attendant

namespace attendant {
bool BleBridge::isConnected() const {
    return connected_;
}

bool BleBridge::locked() const {
    return session_.locked();
}
} // namespace attendant
