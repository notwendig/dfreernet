/**
 * @file BleServer.h
 * @brief Authenticated ble gatt peripheral for remote bgm clients.
 */
#pragma once
#include "BleBridge.h"
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QPointer>

namespace attendant {
/**
 * @brief Authenticated BLE GATT peripheral for remote BGM clients.
 */
class BleServer final : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Constructs authenticated ble gatt peripheral for remote bgm clients.
     * @param controller Controller supplied by the caller.
     * @param key Private authentication key; never logged.
     * @param name Display, object or resource name.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    BleServer(AttendantController *controller, const QByteArray &key, QString name,
              QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this ble server instance.
     */
    ~BleServer() override;
    /**
     * @brief Starts ble server.
     */
    void start();
    /**
     * @brief Clears active input and requires the appropriate neutral or release barrier.
     */
    void stop();
  signals:
    /**
     * @brief Performs status changed for ble server.
     * @param text Input or display text.
     * @param error Error supplied by the caller.
     */
    void statusChanged(QString text, bool error = false);

  private:
    /**
     * @brief Bridge retained by this instance.
     */
    BleBridge bridge_;
    /**
     * @brief Name retained by this instance.
     */
    QString name_;
    /**
     * @brief Key retained by this instance.
     */
    QByteArray key_, challenge_ /**< @brief Challenge value or retained state. */;
    /**
     * @brief Controller retained by this instance.
     */
    QPointer<QLowEnergyController> controller_;
    /**
     * @brief Service retained by this instance.
     */
    QPointer<QLowEnergyService> service_;
    /**
     * @brief Metadata timer retained by this instance.
     */
    QTimer metadataTimer_;
    /**
     * @brief Metadata queue retained by this instance.
     */
    QList<QByteArray> metadataQueue_;
    /**
     * @brief Message retained by this instance.
     */
    quint16 message_ = 0;
    /**
     * @brief Running retained by this instance.
     */
    bool running_ = false,
         advertisingFailed_ /**< @brief Advertising failed value or retained state. */ = false;
    /**
     * @brief Performs publish for ble server.
     * @param uuid Uuid supplied by the caller.
     * @param data Input bytes or value data for the operation.
     */
    void publish(const char *uuid, const QByteArray &data);
};
} // namespace attendant
