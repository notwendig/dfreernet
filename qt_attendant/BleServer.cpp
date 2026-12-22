/**
 * @file BleServer.cpp
 * @brief Authenticated ble gatt peripheral for remote bgm clients.
 */
#include "BleServer.h"
#include <QBluetoothLocalDevice>
#include <QCoreApplication>
#include <QLowEnergyAdvertisingData>
#include <QLowEnergyAdvertisingParameters>
#include <QLowEnergyCharacteristicData>
#include <QLowEnergyDescriptorData>
#include <QLowEnergyServiceData>

namespace attendant {
namespace { /**
             * @brief Returns the text value.
             * @param s S supplied by the caller.
             * @return The text result.
             */

QString text(const char *s) {
    return QCoreApplication::translate("RNet", s);
}
} // namespace

BleServer::BleServer(AttendantController *controller, const QByteArray &key, QString name,
                     QObject *parent)
    : QObject(parent), bridge_(controller, key, this), name_(std::move(name)), key_(key) {
    auto *adapter = new QBluetoothLocalDevice(this);
    // Some Bluetooth 4.0 adapters cannot advertise connectably while a BLE
    // mouse/other central-role connection exists. Retry once on disconnect,
    // without restarting the CAN participant or polling the radio in a loop.
    connect(adapter, &QBluetoothLocalDevice::deviceDisconnected, this, [this] {
        if (!running_ || !advertisingFailed_)
            return;
        const auto current = controller_;
        QTimer::singleShot(300, this, [this, current] {
            if (running_ && advertisingFailed_ && current == controller_)
                start();
        });
    });
    connect(&bridge_, &BleBridge::statusChanged, this,
            [this](const QByteArray &data) { publish(ble::statusUuid, data); });
    connect(&bridge_, &BleBridge::metadataChanged, this,
            [this](const QByteArray &data) { metadataQueue_ = ble::fragments(data, ++message_); });
    metadataTimer_.setInterval(10);
    connect(&metadataTimer_, &QTimer::timeout, this, [this] {
        if (!metadataQueue_.isEmpty())
            publish(ble::namesUuid, metadataQueue_.takeFirst());
    });
}

BleServer::~BleServer() {
    stop();
}

void BleServer::publish(const char *uuid, const QByteArray &data) {
    if (service_)
        service_->writeCharacteristic(
            service_->characteristic(QBluetoothUuid(QString::fromLatin1(uuid))), data);
}

void BleServer::stop() {
    running_ = false;
    advertisingFailed_ = false;
    metadataTimer_.stop();
    metadataQueue_.clear();
    bridge_.disconnected();
    if (controller_) {
        controller_->disconnect(this);
        controller_->stopAdvertising();
        controller_->disconnectFromDevice();
        controller_->deleteLater();
        controller_ = nullptr;
        service_ = nullptr;
    }
}

void BleServer::start() {
    stop();
    running_ = true;
    if (!QBluetoothLocalDevice().isValid()) {
        advertisingFailed_ = true;
        emit statusChanged(text("Bluetooth adapter unavailable"), true);
        return;
    }
    controller_ = QLowEnergyController::createPeripheral(this);
    QLowEnergyServiceData data;
    data.setType(QLowEnergyServiceData::ServiceTypePrimary);
    data.setUuid(QBluetoothUuid(QString::fromLatin1(ble::serviceUuid)));
    const auto encrypted = QBluetooth::AttAccessConstraint::AttEncryptionRequired |
                           QBluetooth::AttAccessConstraint::AttAuthenticationRequired;
    auto add = [&](const char *uuid, QLowEnergyCharacteristic::PropertyTypes properties, int min,
                   int max, const QByteArray &initial, bool secret) {
        QLowEnergyCharacteristicData item;
        item.setUuid(QBluetoothUuid(QString::fromLatin1(uuid)));
        item.setProperties(properties);
        item.setValueLength(min, max);
        item.setValue(initial);
        if (secret) {
            item.setReadConstraints(encrypted);
            item.setWriteConstraints(encrypted);
        }
        if (properties & QLowEnergyCharacteristic::Notify) {
            QLowEnergyDescriptorData ccc(
                QBluetoothUuid(QBluetoothUuid::DescriptorType::ClientCharacteristicConfiguration),
                QByteArray(2, '\0'));
            ccc.setWritePermissions(true, encrypted);
            item.addDescriptor(ccc);
        }
        data.addCharacteristic(item);
    };
    add(ble::challengeUuid, QLowEnergyCharacteristic::Read, 16, 16, ble::randomBytes(16), false);
    add(ble::authenticateUuid, QLowEnergyCharacteristic::Read | QLowEnergyCharacteristic::Write, 16,
        16, QByteArray(16, '\0'), true);
    add(ble::commandUuid,
        QLowEnergyCharacteristic::Write | QLowEnergyCharacteristic::WriteNoResponse, 18, 20,
        QByteArray(18, '\0'), true);
    add(ble::statusUuid, QLowEnergyCharacteristic::Read | QLowEnergyCharacteristic::Notify, 20, 20,
        bridge_.status(), true);
    add(ble::namesUuid, QLowEnergyCharacteristic::Read | QLowEnergyCharacteristic::Notify, 0, 20,
        {}, true);
    service_ = controller_->addService(data, controller_);
    if (!service_) {
        emit statusChanged(text("BLE service could not be created"), true);
        stop();
        return;
    }
    const auto current = controller_;
    connect(
        service_, &QLowEnergyService::characteristicChanged, this,
        [this, current](const QLowEnergyCharacteristic &characteristic, const QByteArray &value) {
            if (!current || controller_ != current)
                return;
            if (characteristic.uuid() ==
                QBluetoothUuid(QString::fromLatin1(ble::authenticateUuid))) {
                if (bridge_.authenticate(value)) {
                    publish(ble::authenticateUuid, ble::serverAuthenticationTag(key_, challenge_));
                    emit statusChanged(text("BLE remote authenticated"));
                } else if (bridge_.locked() && controller_)
                    controller_->disconnectFromDevice();
            } else if (characteristic.uuid() ==
                       QBluetoothUuid(QString::fromLatin1(ble::commandUuid))) {
                bridge_.command(value);
                if (bridge_.locked() && controller_)
                    controller_->disconnectFromDevice();
            }
        });
    auto established = [this, current] {
        if (!current || controller_ != current || bridge_.isConnected())
            return;
        advertisingFailed_ = false;
        metadataQueue_.clear();
        challenge_ = bridge_.connected();
        publish(ble::challengeUuid, challenge_);
        emit statusChanged(text("BLE connected; waiting for authentication"));
    };
    connect(controller_, &QLowEnergyController::connected, this, established);
    // BlueZ DBus peripheral reports ConnectedState without emitting connected().
    connect(controller_, &QLowEnergyController::stateChanged, this,
            [established](QLowEnergyController::ControllerState state) {
                if (state == QLowEnergyController::ConnectedState)
                    established();
            });
    connect(controller_, &QLowEnergyController::disconnected, this, [this, current] {
        if (!current || controller_ != current)
            return;
        bridge_.disconnected();
        emit statusChanged(text("BLE disconnected; return requested"));
        if (running_)
            QTimer::singleShot(200, this, [this, current] {
                if (running_ && current && controller_ == current)
                    start();
            });
    });
    connect(
        controller_, &QLowEnergyController::errorOccurred, this,
        [this, current](QLowEnergyController::Error code) {
            if (!current || controller_ != current)
                return;
            advertisingFailed_ = code == QLowEnergyController::AdvertisingError;
            const auto error =
                advertisingFailed_
                    ? text("BLE advertising failed. Check simultaneous Bluetooth connections or "
                           "use a separate adapter. Retrying after a Bluetooth device disconnects.")
                    : (controller_ ? controller_->errorString() : text("BLE error"));
            bridge_.disconnected();
            emit statusChanged(error, true);
        });
    QLowEnergyAdvertisingData advertising;
    advertising.setDiscoverability(QLowEnergyAdvertisingData::DiscoverabilityGeneral);
    advertising.setServices({QBluetoothUuid(QString::fromLatin1(ble::serviceUuid))});
    // Flags + one 128-bit service + a short name fit the baseline advertisement.
    advertising.setLocalName(name_.left(8));
    controller_->startAdvertising(QLowEnergyAdvertisingParameters(), advertising);
    metadataTimer_.start();
    emit statusChanged(text("BLE advertising requested: %1").arg(name_.left(8)));
}
} // namespace attendant
