#pragma once
#include <QByteArray>
#include <QtGlobal>

namespace attendant {
// The verified local PM is slot 3. 1C0C0X00 broadcasts one percentage byte;
// see can2RNET's periodic-frame dictionary and the local startup capture.
class BatteryStatus {
public:
    static constexpr quint32 frameId=0x1c0c0300;
    static constexpr qint64 staleAfterMs=5000;
    void reset(){percent_=-1;received_=-1;sleeping_=false;}
    void powerOff(){reset();sleeping_=true;}
    void receive(quint32 id,const QByteArray &data,qint64 now) {
        if(id==0x00c&&data.isEmpty()){reset();return;}
        if(id==0&&data.isEmpty()){powerOff();return;}
        if(sleeping_||id!=frameId||data.size()!=1||now<0)return;
        const int value=quint8(data[0]);
        if(value>100)return;
        percent_=value;received_=now;
    }
    int percent(qint64 now) const {
        return received_<0||now<received_||now-received_>=staleAfterMs?-1:percent_;
    }
private:
    int percent_=-1;
    qint64 received_=-1;
    bool sleeping_=false;
};
}
