/**
 * @file RemoteClient.h
 * @brief Authenticated ble client maintaining neutral input and status freshness.
 */
#pragma once
#include "../qt_attendant/ble/Reassembly.h"
#include "../qt_attendant/ble/Status.h"
#include "../qt_attendant/ble_protocol.h"
#include <QBluetoothDeviceDiscoveryAgent>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QPointer>
#include <QTimer>

namespace attendant {
/**
 * @brief Authenticated BLE client maintaining neutral input and status freshness.
 */
class RemoteClient final : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Constructs authenticated ble client maintaining neutral input and status freshness.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit RemoteClient(QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this remote client instance.
     */
    ~RemoteClient() override;
    /**
     * @brief Performs scan for remote client.
     */
    void scan();
    /**
     * @brief Returns device names for this remote client.
     * @return The device names result.
     */
    QStringList deviceNames() const;
    /**
     * @brief Connects device.
     * @param index Item or byte position.
     * @param key Settings, object or lookup key.
     */
    void connectDevice(int index, const QString &key);
    /**
     * @brief Ends the BLE connection and discards session-specific state.
     */
    void disconnectDevice();
    /**
     * @brief Updates axes.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void setAxes(double x, double y);
    /**
     * @brief Updates foreground status and releases remote control when the app is inactive.
     * @param active Active supplied by the caller.
     */
    void setForeground(bool active);
    /**
     * @brief Performs action for remote client.
     * @param operation Operation supplied by the caller.
     * @param speed Requested speed setting.
     */
    void action(ble::Operation operation, int speed = 0);
    /**
     * @brief Reports whether all required readiness conditions have been verified.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool ready() const;
    /**
     * @brief Returns state for this remote client.
     * @return The state result.
     */
    const ble::Status &state() const;
    /**
     * @brief Returns names for this remote client.
     * @return The names result.
     */
    QJsonObject names() const;
    /**
     * @brief Returns message for this remote client.
     * @return The message result.
     */
    QString message() const;
    /**
     * @brief Performs demonstrate for remote client.
     * @param mode Requested controller or display mode.
     */
    void demonstrate(int mode = 1);
  signals:
    /**
     * @brief Performs changed for remote client.
     */
    void changed();
    /**
     * @brief Performs devices changed for remote client.
     */
    void devicesChanged();

  private:
    /**
     * @brief Scanner retained by this instance.
     */
    QPointer<QBluetoothDeviceDiscoveryAgent> scanner_;
    /**
     * @brief Devices retained by this instance.
     */
    QList<QBluetoothDeviceInfo> devices_;
    /**
     * @brief Controller retained by this instance.
     */
    QPointer<QLowEnergyController> controller_;
    /**
     * @brief Service retained by this instance.
     */
    QPointer<QLowEnergyService> service_;
    /**
     * @brief Clock retained by this instance.
     */
    QElapsedTimer clock_;
    /**
     * @brief Timer retained by this instance.
     */
    QTimer timer_;
    /**
     * @brief Key retained by this instance.
     */
    QByteArray key_, challenge_ /**< @brief Challenge value or retained state. */;
    /**
     * @brief State retained by this instance.
     */
    ble::Status state_;
    /**
     * @brief Reassembly retained by this instance.
     */
    ble::Reassembly reassembly_;
    /**
     * @brief Names retained by this instance.
     */
    QJsonObject names_;
    /**
     * @brief Message retained by this instance.
     */
    QString message_;
    /**
     * @brief Sequence retained by this instance.
     */
    quint32 sequence_ = 0;
    /**
     * @brief Proof retries retained by this instance.
     */
    int proofRetries_ = 0;
    /**
     * @brief Attempt retained by this instance.
     */
    quint64 attempt_ = 0;
    /**
     * @brief Last status retained by this instance.
     */
    qint64 lastStatus_ = 0, lastUi_ /**< @brief Last ui value or retained state. */ = -1,
           lastMetadataRequest_ /**< @brief Last metadata request value or retained state. */ =
               -5000;
    /**
     * @brief X retained by this instance.
     */
    int x_ = 0, y_ /**< @brief Y value or retained state. */ = 0;
    /**
     * @brief Verified retained by this instance.
     */
    bool verified_ = false, haveStatus_ /**< @brief Have status value or retained state. */ = false,
         foreground_ /**< @brief Foreground value or retained state. */ = true,
         demo_ /**< @brief Demo value or retained state. */ = false;
    /**
     * @brief Starts scan.
     */
    void startScan();
    /**
     * @brief Starts connection.
     * @param device Device supplied by the caller.
     */
    void startConnection(const QBluetoothDeviceInfo &device);
    /**
     * @brief Performs discover for remote client.
     */
    void discover();
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param characteristic Characteristic supplied by the caller.
     * @param data Input bytes or value data for the operation.
     */
    void receive(const QLowEnergyCharacteristic &characteristic, const QByteArray &data);
    /**
     * @brief Performs tick for remote client.
     */
    void tick();
    /**
     * @brief Sends the validated frame through this transport.
     * @param operation Operation supplied by the caller.
     * @param x Horizontal joystick value.
     * @param y Vertical joystick value.
     * @param speed Requested speed setting.
     */
    void send(ble::Operation operation, int x = 0, int y = 0, int speed = 0);
    /**
     * @brief Performs fail for remote client.
     * @param message User-facing error text or fragment message identifier.
     */
    void fail(const QString &message);
};
} // namespace attendant
