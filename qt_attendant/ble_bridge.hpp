#pragma once
#include "ble_protocol.hpp"
#include <QObject>
#include <QElapsedTimer>
#include <QTimer>
namespace attendant {
class AttendantController;
class BleBridge final:public QObject {
    Q_OBJECT
public:
    BleBridge(AttendantController *,const QByteArray &key,QObject *parent=nullptr);
    QByteArray connected();
    bool isConnected() const{return connected_;}
    void disconnected();
    bool authenticate(const QByteArray &);
    bool command(const QByteArray &);
    QByteArray status() const;
    QByteArray metadata() const;
    bool locked() const{return session_.locked();}
signals:
    void statusChanged(QByteArray);
    void metadataChanged(QByteArray);
private:
    AttendantController *controller_;
    ble::Session session_;
    QElapsedTimer clock_;
    QTimer timer_;
    quint32 generation_=1;
    qint64 lastAxes_=-1,lastMetadataSent_=-2000;
    bool connected_=false,returnRequested_=false;
    QByteArray signature_,metadata_,challenge_;
    void update();
    void tick();
};
}
