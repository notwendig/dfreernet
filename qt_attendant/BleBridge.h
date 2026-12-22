/**
 * @file BleBridge.h
 * @brief Adapter connecting authenticated ble operations to the linux bgm controller.
 */
#pragma once
#include "ble/Session.h"
#include "ble_protocol.h"
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

namespace attendant {
class AttendantController;

/**
 * @brief Adapter connecting authenticated BLE operations to the Linux BGM controller.
 */
class BleBridge final : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Constructs adapter connecting authenticated ble operations to the linux bgm
     * controller.
     * @param controller Controller supplied by the caller.
     * @param key Private authentication key; never logged.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    BleBridge(AttendantController *controller, const QByteArray &key, QObject *parent = nullptr);
    /**
     * @brief Returns the connected value.
     * @return The connected result.
     */
    QByteArray connected();
    /**
     * @brief Reports whether connected.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool isConnected() const;
    /**
     * @brief Performs disconnected for ble bridge.
     */
    void disconnected();
    /**
     * @brief Returns the authenticate value.
     * @param tag Tag supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool authenticate(const QByteArray &tag);
    /**
     * @brief Returns the command value.
     * @param data Input bytes or value data for the operation.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool command(const QByteArray &data);
    /**
     * @brief Returns status for this ble bridge.
     * @return The status result.
     */
    QByteArray status() const;
    /**
     * @brief Returns metadata for this ble bridge.
     * @return The metadata result.
     */
    QByteArray metadata() const;
    /**
     * @brief Returns locked for this ble bridge.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool locked() const;
  signals:
    /**
     * @brief Performs status changed for ble bridge.
     * @param data Input bytes or value data for the operation.
     */
    void statusChanged(QByteArray data);
    /**
     * @brief Performs metadata changed for ble bridge.
     * @param data Input bytes or value data for the operation.
     */
    void metadataChanged(QByteArray data);

  private:
    /**
     * @brief Controller retained by this instance.
     */
    AttendantController *controller_;
    /**
     * @brief Session retained by this instance.
     */
    ble::Session session_;
    /**
     * @brief Clock retained by this instance.
     */
    QElapsedTimer clock_;
    /**
     * @brief Timer retained by this instance.
     */
    QTimer timer_;
    /**
     * @brief Generation retained by this instance.
     */
    quint32 generation_ = 1;
    /**
     * @brief Last axes retained by this instance.
     */
    qint64 lastAxes_ = -1;
    /**
     * @brief Connected retained by this instance.
     */
    bool connected_ = false,
         returnRequested_ /**< @brief Return requested value or retained state. */ = false;
    /**
     * @brief Signature retained by this instance.
     */
    QByteArray signature_, metadata_ /**< @brief Metadata value or retained state. */,
        challenge_ /**< @brief Challenge value or retained state. */;
    /**
     * @brief Updates ble bridge.
     */
    void update();
    /**
     * @brief Performs tick for ble bridge.
     */
    void tick();
};
} // namespace attendant
