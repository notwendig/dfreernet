#include "ble_protocol.hpp"
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QSaveFile>
#include <QtEndian>
#include <stdexcept>
namespace attendant::ble {
namespace {
void put(QByteArray &data,int offset,quint32 value){qToLittleEndian(value,data.data()+offset);}
quint32 get(const QByteArray &data,int offset){return qFromLittleEndian<quint32>(data.constData()+offset);}
}
QByteArray encode(const Command &command) {
    QByteArray data(10,'\0');data[0]=char(command.operation);put(data,1,command.sequence);
    for(int i=0;i<3;++i)data[5+i]=char(command.tick>>(8*i));
    qToLittleEndian(quint16(command.generation),data.data()+8);
    if(command.operation==Operation::Axes){data+=char(command.x);data+=char(command.y);}
    if(command.operation==Operation::SetSpeed||command.operation==Operation::ButtonFunction)data+=char(command.speed);
    return data;
}
std::optional<Command> decodeCommand(const QByteArray &data) {
    if(data.size()<10||data.size()>12)return {};
    const auto op=quint8(data[0]);if(op<1||op>quint8(Operation::ButtonFunction))return {};
    quint32 tick=0;for(int i=0;i<3;++i)tick|=quint32(quint8(data[5+i]))<<(8*i);
    Command command{Operation(op),get(data,1),tick,qFromLittleEndian<quint16>(data.constData()+8)};
    const auto expected=command.operation==Operation::Axes?12:(command.operation==Operation::SetSpeed||command.operation==Operation::ButtonFunction)?11:10;
    if(data.size()!=expected||!command.sequence)return {};
    if(command.operation==Operation::Axes){
        command.x=qint8(data[10]);command.y=qint8(data[11]);
        if(qAbs(command.x)>100||qAbs(command.y)>100||command.x*command.x+command.y*command.y>10201)return {};
    }
    if(command.operation==Operation::SetSpeed){command.speed=quint8(data[10]);if(command.speed>100)return {};}
    if(command.operation==Operation::ButtonFunction)command.speed=quint8(data[10]);
    return command;
}
QByteArray signCommand(const Command &command,const QByteArray &key,const QByteArray &challenge) {
    if(key.size()!=16||challenge.size()!=16)return {};
    auto data=encode(command);
    data+=QMessageAuthenticationCode::hash(QByteArrayLiteral("dfreernet.bgmble.command.v1")+challenge+data,key,QCryptographicHash::Sha256).left(8);
    return data;
}
QByteArray encode(const Status &status) {
    QByteArray data(20,'\0');data[0]=1;data[1]=char(status.flags);data[2]=char(status.mode);data[3]=char(status.speed);
    data[4]=char(status.x);data[5]=char(status.y);data[6]=char(status.axis);data[7]=char(status.revision);
    put(data,8,status.tick);put(data,12,status.generation);put(data,16,status.ack);return data;
}
std::optional<Status> decodeStatus(const QByteArray &data) {
    if(data.size()!=20||data[0]!=1||quint8(data[2])<1||quint8(data[2])>2||quint8(data[3])>100)return {};
    Status status{quint8(data[1]),quint8(data[2]),quint8(data[3]),quint8(data[6]),quint8(data[7]),qint8(data[4]),qint8(data[5]),get(data,8),get(data,12),get(data,16)};
    if(qAbs(status.x)>100||qAbs(status.y)>100||status.x*status.x+status.y*status.y>10201||(status.axis&&(status.axis<0x20||status.axis>0x2f)))return {};
    return status;
}
QByteArray authenticationTag(const QByteArray &key,const QByteArray &challenge) {
    if(key.size()!=16||challenge.size()!=16)return {};
    return QMessageAuthenticationCode::hash(QByteArrayLiteral("dfreernet.bgmble.v1")+challenge,key,QCryptographicHash::Sha256).left(16);
}
QByteArray serverAuthenticationTag(const QByteArray &key,const QByteArray &challenge) {
    if(key.size()!=16||challenge.size()!=16)return {};
    return QMessageAuthenticationCode::hash(QByteArrayLiteral("dfreernet.bgmble.server.v1")+challenge,key,QCryptographicHash::Sha256).left(16);
}
QByteArray randomBytes(int count) {QByteArray bytes(count,'\0');for(auto &byte:bytes)byte=char(QRandomGenerator::system()->generate()&255);return bytes;}
QByteArray loadOrCreateKey(const QString &path) {
    if(QFileInfo::exists(path)) {
        QFile input(path);if(!input.open(QIODevice::ReadOnly)||input.size()!=32)throw std::runtime_error("Invalid BLE key file");
        const auto hex=input.readAll();const auto key=QByteArray::fromHex(hex);
        if(key.size()!=16||key.toHex()!=hex.toLower())throw std::runtime_error("Invalid BLE key encoding");
        if(!input.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner))throw std::runtime_error("Cannot protect BLE key");
        return key;
    }
    if(!QDir().mkpath(QFileInfo(path).absolutePath()))throw std::runtime_error("Cannot create private BLE key directory");
    const auto key=randomBytes(16);QSaveFile output(path);
    if(!output.open(QIODevice::WriteOnly)||!output.setPermissions(QFileDevice::ReadOwner|QFileDevice::WriteOwner)||output.write(key.toHex())!=32||!output.commit())throw std::runtime_error("Cannot save BLE key");
    return key;
}
QByteArray Session::connect(qint64 now){disconnect();challenge_=randomBytes(16);authDeadline_=now+60000;return challenge_;}
void Session::disconnect(){authenticated_=false;sequence_=0;failures_=0;challenge_.clear();authDeadline_=0;}
bool Session::authenticate(const QByteArray &tag,qint64 now) {
    if(locked()||challenge_.size()!=16||now>authDeadline_||authenticated_)return false;
    const auto expected=authenticationTag(key_,challenge_);unsigned difference=unsigned(tag.size()!=16||expected.size()!=16);
    for(int i=0;i<16;++i)difference|=quint8(i<tag.size()?tag[i]:0)^quint8(i<expected.size()?expected[i]:0);
    if(difference){++failures_;return false;}
    authenticated_=true;return true;
}
std::optional<Command> Session::accept(const QByteArray &data,quint32 now,quint32 generation) {
    if(!authenticated_||data.size()<18||data.size()>20)return {};
    const auto payload=data.left(data.size()-8);
    const auto expected=QMessageAuthenticationCode::hash(QByteArrayLiteral("dfreernet.bgmble.command.v1")+challenge_+payload,key_,QCryptographicHash::Sha256).left(8);
    unsigned difference=0;for(int i=0;i<8;++i)difference|=quint8(expected[i])^quint8(data[data.size()-8+i]);
    if(difference){if(++failures_>=3)authenticated_=false;return {};}
    const auto command=decodeCommand(payload);
    if(!command||command->sequence<=sequence_||command->generation!=(generation&0xffff)||((now-command->tick)&0xffffff)>200)return {};
    sequence_=command->sequence;return command;
}
QList<QByteArray> fragments(const QByteArray &data,quint16 message) {
    QList<QByteArray> output;const int count=(data.size()+15)/16;if(count<1||count>255)return output;
    for(int i=0;i<count;++i){QByteArray packet(4,'\0');qToLittleEndian(message,packet.data());packet[2]=char(i);packet[3]=char(count);packet+=data.mid(i*16,16);output+=packet;}return output;
}
std::optional<QByteArray> Reassembly::receive(const QByteArray &packet,qint64 now) {
    if(packet.size()<5||packet.size()>20){reset();return {};}
    const auto message=qFromLittleEndian<quint16>(packet.constData());const int index=quint8(packet[2]),count=quint8(packet[3]);
    if(!count||index>=count||(index<count-1&&packet.size()!=20)){reset();return {};}
    if(!index){reset();message_=message;count_=count;deadline_=now+3000;}
    if(now>deadline_||message!=message_||count!=count_||index!=next_){reset();return {};}
    data_+=packet.mid(4);++next_;if(next_!=count_)return {};
    const auto result=data_;reset();return result;
}
}
