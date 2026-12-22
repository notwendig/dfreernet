/**
 * @file RemoteClient.cpp
 * @brief Authenticated ble client maintaining neutral input and status freshness.
 */
#include "RemoteClient.h"
#include "../qt_attendant/ble/Command.h"
#include "../qt_attendant/ble/Session.h"
#include <QBluetoothLocalDevice>
#include <QBluetoothPermission>
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSettings>
#include <cmath>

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

RemoteClient::RemoteClient(QObject *parent) : QObject(parent) {
    clock_.start();
    timer_.setInterval(50);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &RemoteClient::tick);
    timer_.start();
    message_ = text("Find the Linux BGM and enter its connection key");
}

RemoteClient::~RemoteClient() {
    disconnectDevice();
}

QStringList RemoteClient::deviceNames() const {
    QStringList result;
    for (const auto &device : devices_)
        result += device.name() + " · " + device.address().toString();
    return result;
}

void RemoteClient::scan() {
    if (demo_)
        return;
    QBluetoothPermission permission;
    permission.setCommunicationModes(QBluetoothPermission::Access);
    if (qApp->checkPermission(permission) == Qt::PermissionStatus::Undetermined) {
        qApp->requestPermission(permission, this, [this](const QPermission &result) {
            if (result.status() == Qt::PermissionStatus::Granted)
                startScan();
            else
                fail(text("Bluetooth permission denied"));
        });
        return;
    }
    if (qApp->checkPermission(permission) != Qt::PermissionStatus::Granted) {
        fail(text("Allow Nearby devices in Android settings"));
        return;
    }
    startScan();
}

void RemoteClient::startScan() {
    disconnectDevice();
    devices_.clear();
    emit devicesChanged();
    if (scanner_) {
        scanner_->stop();
        scanner_->deleteLater();
    }
    scanner_ = new QBluetoothDeviceDiscoveryAgent(this);
    scanner_->setLowEnergyDiscoveryTimeout(10000);
    auto device = [this](const QBluetoothDeviceInfo &info) {
        if (!info.serviceUuids().contains(QBluetoothUuid(QString::fromLatin1(ble::serviceUuid))))
            return;
        for (auto &existing : devices_)
            if (existing.address() == info.address()) {
                existing = info;
                emit devicesChanged();
                return;
            }
        devices_ += info;
        emit devicesChanged();
    };
    connect(scanner_, &QBluetoothDeviceDiscoveryAgent::deviceDiscovered, this, device);
    connect(
        scanner_, &QBluetoothDeviceDiscoveryAgent::deviceUpdated, this,
        [device](const QBluetoothDeviceInfo &info, QBluetoothDeviceInfo::Fields) { device(info); });
    connect(scanner_, &QBluetoothDeviceDiscoveryAgent::errorOccurred, this,
            [this](QBluetoothDeviceDiscoveryAgent::Error) { fail(scanner_->errorString()); });
    connect(scanner_, &QBluetoothDeviceDiscoveryAgent::finished, this, [this] {
        message_ = devices_.isEmpty() ? text("No BGM found; enable BLE on Linux")
                                      : text("Select a BGM and connect");
        emit changed();
    });
    message_ = text("Searching for BGM…");
    emit changed();
    scanner_->start(QBluetoothDeviceDiscoveryAgent::LowEnergyMethod);
}

void RemoteClient::connectDevice(int index, const QString &key) {
    if (index < 0 || index >= devices_.size())
        return;
    const auto cleaned = key.trimmed();
    static const QRegularExpression syntax("^[0-9a-fA-F]{32}$");
    if (!syntax.match(cleaned).hasMatch()) {
        fail(text("Enter the 32 hexadecimal characters shown on Linux"));
        return;
    }
    const auto device = devices_[index];
    disconnectDevice();
    key_ = QByteArray::fromHex(cleaned.toLatin1());
    const auto attempt = attempt_;
    QSettings saved;
    saved.setValue("ble/key", QString::fromLatin1(key_.toHex()));
    saved.sync();
    QFile::setPermissions(saved.fileName(), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    if (scanner_)
        scanner_->stop();
    // Pairing creates the encrypted BLE link required by the Linux GATT service.
    auto *local = new QBluetoothLocalDevice(this);
    if (local->pairingStatus(device.address()) != QBluetoothLocalDevice::Unpaired) {
        local->deleteLater();
        startConnection(device);
        return;
    }
    connect(local, &QBluetoothLocalDevice::pairingFinished, this,
            [this, local, device, attempt](QBluetoothAddress address,
                                           QBluetoothLocalDevice::Pairing pairing) {
                if (address != device.address())
                    return;
                if (attempt != attempt_) {
                    local->deleteLater();
                    return;
                }
                local->deleteLater();
                if (pairing == QBluetoothLocalDevice::Unpaired)
                    fail(text("Pairing was not completed"));
                else
                    startConnection(device);
            });
    connect(local, &QBluetoothLocalDevice::errorOccurred, this,
            [this, local, attempt](QBluetoothLocalDevice::Error) {
                local->deleteLater();
                if (attempt == attempt_)
                    fail(text("Pair the phone with Linux in Bluetooth settings, then reconnect"));
            });
    message_ = text("Confirm Bluetooth pairing on Android and Linux");
    emit changed();
    local->requestPairing(device.address(), QBluetoothLocalDevice::Paired);
}

void RemoteClient::startConnection(const QBluetoothDeviceInfo &device) {
    controller_ = QLowEnergyController::createCentral(device, this);
    const auto current = controller_;
    const auto attempt = attempt_;
    connect(controller_, &QLowEnergyController::connected, this, [this, current, attempt] {
        if (!current || current != controller_ || attempt != attempt_)
            return;
        message_ = text("Discovering BGM service…");
        emit changed();
        controller_->discoverServices();
    });
    connect(controller_, &QLowEnergyController::discoveryFinished, this, [this, current, attempt] {
        if (current && current == controller_ && attempt == attempt_)
            discover();
    });
    connect(controller_, &QLowEnergyController::disconnected, this, [this, current, attempt] {
        if (!current || current != controller_ || attempt != attempt_)
            return;
        fail(text("Disconnected; take control explicitly after reconnecting"));
    });
    connect(controller_, &QLowEnergyController::errorOccurred, this,
            [this, current, attempt](QLowEnergyController::Error) {
                if (!current || current != controller_ || attempt != attempt_)
                    return;
                const auto message = controller_ ? controller_->errorString() : text("BLE error");
                fail(message);
            });
    message_ = text("Connecting…");
    emit changed();
    controller_->connectToDevice();
}

void RemoteClient::discover() {
    if (!controller_ ||
        !controller_->services().contains(QBluetoothUuid(QString::fromLatin1(ble::serviceUuid)))) {
        fail(text("BGM service not found"));
        return;
    }
    service_ = controller_->createServiceObject(
        QBluetoothUuid(QString::fromLatin1(ble::serviceUuid)), controller_);
    if (!service_) {
        fail(text("BGM service not found"));
        return;
    }
    const auto current = service_;
    const auto attempt = attempt_;
    auto received = [this, current, attempt](const QLowEnergyCharacteristic &item,
                                             const QByteArray &value) {
        if (current && current == service_ && attempt == attempt_)
            receive(item, value);
    };
    connect(service_, &QLowEnergyService::characteristicChanged, this, received);
    connect(service_, &QLowEnergyService::characteristicRead, this, received);
    connect(service_, &QLowEnergyService::characteristicWritten, this,
            [this, current, attempt](const QLowEnergyCharacteristic &characteristic,
                                     const QByteArray &) {
                if (!current || current != service_ || attempt != attempt_)
                    return;
                if (characteristic.uuid() ==
                    QBluetoothUuid(QString::fromLatin1(ble::authenticateUuid)))
                    service_->readCharacteristic(characteristic);
            });
    connect(service_, &QLowEnergyService::errorOccurred, this,
            [this, current, attempt](QLowEnergyService::ServiceError) {
                if (!current || current != service_ || attempt != attempt_)
                    return;
                fail(text("BLE operation failed; check pairing and the connection key"));
            });
    connect(service_, &QLowEnergyService::stateChanged, this,
            [this, current, attempt](QLowEnergyService::ServiceState state) {
                if (!current || current != service_ || attempt != attempt_)
                    return;
                if (state != QLowEnergyService::RemoteServiceDiscovered)
                    return;
                for (const auto *uuid : {ble::challengeUuid, ble::authenticateUuid,
                                         ble::commandUuid, ble::statusUuid, ble::namesUuid})
                    if (!service_->characteristic(QBluetoothUuid(QString::fromLatin1(uuid)))
                             .isValid()) {
                        fail(text("Incomplete BGM service"));
                        return;
                    }
                for (const auto *uuid : {ble::statusUuid, ble::namesUuid}) {
                    const auto characteristic =
                        service_->characteristic(QBluetoothUuid(QString::fromLatin1(uuid)));
                    const auto ccc = characteristic.descriptor(
                        QBluetoothUuid::DescriptorType::ClientCharacteristicConfiguration);
                    if (!ccc.isValid()) {
                        fail(text("BGM notifications unavailable"));
                        return;
                    }
                    service_->writeDescriptor(ccc, QByteArray::fromHex("0100"));
                }
                service_->readCharacteristic(service_->characteristic(
                    QBluetoothUuid(QString::fromLatin1(ble::challengeUuid))));
            });
    service_->discoverDetails(QLowEnergyService::SkipValueDiscovery);
}

void RemoteClient::receive(const QLowEnergyCharacteristic &characteristic, const QByteArray &data) {
    const auto uuid = characteristic.uuid();
    if (uuid == QBluetoothUuid(QString::fromLatin1(ble::challengeUuid))) {
        if (data.size() != 16) {
            fail(text("Invalid BGM challenge"));
            return;
        }
        challenge_ = data;
        message_ = text("Authenticating…");
        emit changed();
        service_->writeCharacteristic(
            service_->characteristic(QBluetoothUuid(QString::fromLatin1(ble::authenticateUuid))),
            ble::authenticationTag(key_, challenge_));
    } else if (uuid == QBluetoothUuid(QString::fromLatin1(ble::authenticateUuid))) {
        if (data != ble::serverAuthenticationTag(key_, challenge_)) {
            if (proofRetries_++ < 3) {
                const auto attempt = attempt_;
                QTimer::singleShot(100, this, [this, attempt] {
                    if (attempt == attempt_ && service_ && !verified_)
                        service_->readCharacteristic(service_->characteristic(
                            QBluetoothUuid(QString::fromLatin1(ble::authenticateUuid))));
                });
            } else
                fail(text("BGM authentication failed; check the connection key"));
            return;
        }
        verified_ = true;
        message_ = text("Authenticated BLE connection");
        service_->readCharacteristic(
            service_->characteristic(QBluetoothUuid(QString::fromLatin1(ble::statusUuid))));
        emit changed();
    } else if (uuid == QBluetoothUuid(QString::fromLatin1(ble::statusUuid))) {
        const auto state = ble::decodeStatus(data);
        if (!state) {
            fail(text("Invalid BGM status"));
            return;
        }
        const bool reset = !haveStatus_ || state->generation != state_.generation;
        state_ = *state;
        haveStatus_ = true;
        lastStatus_ = clock_.elapsed();
        if (reset)
            x_ = y_ = 0;
        emit changed();
    } else if (uuid == QBluetoothUuid(QString::fromLatin1(ble::namesUuid)) && verified_) {
        const auto complete = reassembly_.receive(data, clock_.elapsed());
        if (!complete)
            return;
        const auto object = QJsonDocument::fromJson(*complete).object();
        for (const auto *field : {"profile", "mode", "axis", "status", "detail"})
            if (!object.value(field).isString() || object.value(field).toString().size() > 300) {
                fail(text("Invalid BGM display names"));
                return;
            }
        names_ = object;
        emit changed();
    }
}

void RemoteClient::disconnectDevice() {
    ++attempt_;
    demo_ = false;
    if (controller_) {
        controller_->disconnect(this);
        if (service_)
            service_->disconnect(this);
        controller_->disconnectFromDevice();
        controller_->deleteLater();
        controller_ = nullptr;
        service_ = nullptr;
    }
    verified_ = haveStatus_ = false;
    sequence_ = 0;
    proofRetries_ = 0;
    x_ = y_ = 0;
    challenge_.clear();
    names_ = {};
    reassembly_.reset();
    state_ = {};
    emit changed();
}

void RemoteClient::fail(const QString &message) {
    disconnectDevice();
    message_ = message;
    emit changed();
}

void RemoteClient::setForeground(bool active) {
    foreground_ = active;
    if (!active && !demo_) {
        if (ready())
            send(ble::Operation::Return);
        disconnectDevice();
        message_ = text("App inactive; return requested");
        emit changed();
    }
}

void RemoteClient::setAxes(double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y)) {
        x_ = y_ = 0;
        return;
    }
    const auto length = std::hypot(x, y);
    if (length > 100) {
        x *= 100 / length;
        y *= 100 / length;
    }
    const int previous = x_;
    x_ = std::lround(x);
    y_ = std::lround(y);
    lastUi_ = clock_.elapsed();
    if (demo_ && (state_.x != x_ || state_.y != y_)) {
        if (state_.mode == 2 && qAbs(x_) > 50 && qAbs(previous) <= 50) {
            state_.axis = quint8(0x20 + (state_.axis - 0x20 + (x_ > 0 ? 1 : 15)) % 16);
            ++state_.revision;
        }
        state_.x = x_;
        state_.y = y_;
        emit changed();
    }
}

void RemoteClient::send(ble::Operation operation, int x, int y, int speed) {
    if (!ready() || !foreground_ || !service_)
        return;
    if (sequence_ == 0xffffffffu) {
        fail(text("Reconnect to start a new control session"));
        return;
    }
    const ble::Command command{operation, ++sequence_, state_.tick, state_.generation, x, y, speed};
    service_->writeCharacteristic(
        service_->characteristic(QBluetoothUuid(QString::fromLatin1(ble::commandUuid))),
        ble::signCommand(command, key_, challenge_), QLowEnergyService::WriteWithoutResponse);
}

void RemoteClient::action(ble::Operation operation, int speed) {
    if (demo_) {
        switch (operation) {
        case ble::Operation::Take:
            state_.flags |= ble::Owned | ble::Held | ble::Remote;
            break;
        case ble::Operation::Return:
            state_.flags &= ~(ble::Owned | ble::Held | ble::Remote);
            break;
        case ble::Operation::Mode:
            state_.mode = state_.mode == 1 ? 2 : 1;
            names_["mode"] = state_.mode == 1 ? "Demo Drive" : "Demo Seating";
            break;
        case ble::Operation::Speed:
            state_.speed = state_.speed >= 100 ? 0 : state_.speed + 20;
            break;
        case ble::Operation::SetSpeed:
            state_.speed = qBound(0, speed, 100);
            break;
        case ble::Operation::Pause:
            state_.flags = (state_.flags | ble::Suspended) &
                           ~(ble::Enabled | ble::Owned | ble::Held | ble::Remote);
            break;
        case ble::Operation::Resume:
            state_.flags = (state_.flags | ble::Enabled) & ~ble::Suspended;
            break;
        default:
            break;
        }
        ++state_.generation;
        state_.x = state_.y = x_ = y_ = 0;
        emit changed();
        return;
    }
    send(operation, 0, 0, speed);
}

void RemoteClient::tick() {
    if (demo_)
        return;
    if (haveStatus_ && clock_.elapsed() - lastStatus_ > 250) {
        fail(text("BLE status timed out; return requested"));
        return;
    }
    if (!ready())
        return;
    if (names_.isEmpty() && clock_.elapsed() - lastMetadataRequest_ > 4000) {
        lastMetadataRequest_ = clock_.elapsed();
        send(ble::Operation::Metadata);
    }
    if (state_.flags & ble::Remote) {
        if (lastUi_ < 0 || clock_.elapsed() - lastUi_ > 150) {
            send(ble::Operation::Return);
            fail(text("Input timed out; return requested"));
            return;
        }
        const bool enabled = (state_.flags & (ble::Owned | ble::Enabled | ble::Held)) ==
                             (ble::Owned | ble::Enabled | ble::Held);
        send(ble::Operation::Axes, enabled ? x_ : 0, enabled ? y_ : 0);
    }
}

void RemoteClient::demonstrate(int mode) {
    demo_ = true;
    verified_ = haveStatus_ = true;
    state_.flags = ble::Powered | ble::Enabled | ble::Owned | ble::Held | ble::Remote |
                   ble::Authenticated | ble::CanResume;
    state_.mode = mode;
    state_.axis = 0x20;
    state_.revision = 1;
    names_ = {
        {"axis_displays",
         QJsonObject{
             {"32", 36}, {"33", 1}, {"34", 7}, {"35", 24}, {"45", 24}, {"46", 16}, {"47", 8}}},
        {"profile", "Demo Attendant"},
        {"mode", mode == 1 ? "Demo Drive" : "Demo Seating"},
        {"axis", "Demo Lift"},
        {"status", "Offline demonstration"},
        {"detail", ""}};
    lastStatus_ = clock_.elapsed();
    emit changed();
}
} // namespace attendant

namespace attendant {
bool RemoteClient::ready() const {
    return demo_ || (verified_ && haveStatus_ && (state_.flags & ble::Authenticated) &&
                     clock_.elapsed() - lastStatus_ < 250);
}

const ble::Status &RemoteClient::state() const {
    return state_;
}

QJsonObject RemoteClient::names() const {
    return names_;
}

QString RemoteClient::message() const {
    return message_;
}
} // namespace attendant
