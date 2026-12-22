#pragma once
#include "ble_bridge.hpp"
#include <QLowEnergyController>
#include <QBluetoothAddress>
#include <QLowEnergyService>
#include <QPointer>
namespace attendant {
class BleServer final:public QObject {
    Q_OBJECT
public:
    BleServer(AttendantController *,const QByteArray &key,QString name,const QBluetoothAddress &adapterAddress={},QObject *parent=nullptr);
    ~BleServer() override;
    void start();
    void stop();
signals:
    void statusChanged(QString text,bool error=false);
private:
    BleBridge bridge_;
    QString name_;
    QBluetoothAddress adapterAddress_;
    QByteArray key_,challenge_;
    QPointer<QLowEnergyController> controller_;
    QPointer<QLowEnergyService> service_;
    QTimer metadataTimer_;
    QList<QByteArray> metadataQueue_;
    quint16 message_=0;
    bool running_=false,advertisingFailed_=false;
    void publish(const char *uuid,const QByteArray &data);
};
}
