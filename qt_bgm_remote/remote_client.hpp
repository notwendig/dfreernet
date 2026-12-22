#pragma once
#include "ble_protocol.hpp"
#include <QBluetoothDeviceDiscoveryAgent>
#include <QLowEnergyController>
#include <QLowEnergyService>
#include <QElapsedTimer>
#include <QJsonObject>
#include <QPointer>
#include <QTimer>
namespace attendant {
class RemoteClient final:public QObject {
    Q_OBJECT
public:
    explicit RemoteClient(QObject *parent=nullptr);
    ~RemoteClient() override;
    void scan();
    void setAdapter(const QBluetoothAddress &);
    QBluetoothAddress adapter() const { return adapter_; }
    QStringList deviceNames() const;
    void connectDevice(int index,const QString &key);
    void disconnectDevice();
    void setAxes(double x,double y);
    void setForeground(bool active);
    void keepInputAlive() { lastUi_=clock_.elapsed(); }
    bool metadataFresh() const { return ready()&&(demo_||clock_.elapsed()-lastMetadata_<3500); }
    void action(ble::Operation operation,int speed=0);
    bool ready() const{return demo_||(verified_&&backendVerified_&&haveStatus_&&(state_.flags&ble::Authenticated)&&clock_.elapsed()-lastStatus_<250);}
    const ble::Status &state() const{return state_;}
    QJsonObject names() const{return names_;}
    QString message() const{return message_;}
    void demonstrate(int mode=1);
signals:
    void changed();
    void devicesChanged();
private:
    QBluetoothAddress adapter_;
    QPointer<QBluetoothDeviceDiscoveryAgent> scanner_;
    QList<QBluetoothDeviceInfo> devices_;
    QPointer<QLowEnergyController> controller_;
    QPointer<QLowEnergyService> service_;
    QElapsedTimer clock_;
    QTimer timer_;
    QByteArray key_,challenge_;
    ble::Status state_;
    ble::Reassembly reassembly_;
    QJsonObject names_;
    QString message_;
    quint32 sequence_=0;
    int proofRetries_=0;
    quint64 attempt_=0;
    qint64 lastMetadata_=-5000;
    qint64 lastStatus_=0,lastUi_=-1,lastMetadataRequest_=-5000;
    int x_=0,y_=0;
    bool backendVerified_=false,verified_=false,haveStatus_=false,foreground_=true,demo_=false;
    void startScan();
    void startConnection(const QBluetoothDeviceInfo &);
    void discover();
    void receive(const QLowEnergyCharacteristic &,const QByteArray &);
    void tick();
    void send(ble::Operation,int x=0,int y=0,int speed=0);
    void fail(const QString &message);
};
}
