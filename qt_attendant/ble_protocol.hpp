#pragma once
#include <QByteArray>
#include <QString>
#include <optional>
namespace attendant::ble {
inline constexpr auto serviceUuid="32189cc0-67e2-4e1b-b743-13f88ba83000";
inline constexpr auto challengeUuid="32189cc0-67e2-4e1b-b743-13f88ba83001";
inline constexpr auto authenticateUuid="32189cc0-67e2-4e1b-b743-13f88ba83002";
inline constexpr auto commandUuid="32189cc0-67e2-4e1b-b743-13f88ba83003";
inline constexpr auto statusUuid="32189cc0-67e2-4e1b-b743-13f88ba83004";
inline constexpr auto namesUuid="32189cc0-67e2-4e1b-b743-13f88ba83005";
enum class Operation:quint8 { Take=1,Return,Mode,Speed,SetSpeed,Pause,Resume,Axes,Metadata,ButtonFunction };
enum Flag:quint8 { Powered=1,Enabled=2,Owned=4,Held=8,Suspended=16,Remote=32,Authenticated=64,CanResume=128 };
struct Command {Operation operation;quint32 sequence=0,tick=0,generation=0;int x=0,y=0,speed=0;};
struct Status {quint8 flags=0,mode=1,speed=20,axis=0,revision=0;int x=0,y=0;quint32 tick=0,generation=0,ack=0;};
QByteArray encode(const Command &);
QByteArray signCommand(const Command &,const QByteArray &key,const QByteArray &challenge);
std::optional<Command> decodeCommand(const QByteArray &);
QByteArray encode(const Status &);
std::optional<Status> decodeStatus(const QByteArray &);
QByteArray authenticationTag(const QByteArray &key,const QByteArray &challenge);
QByteArray serverAuthenticationTag(const QByteArray &key,const QByteArray &challenge);
QByteArray randomBytes(int count);
QByteArray loadOrCreateKey(const QString &file);
class Session {
public:
    explicit Session(QByteArray key):key_(std::move(key)){}
    QByteArray connect(qint64 now);
    void disconnect();
    bool authenticate(const QByteArray &tag,qint64 now);
    std::optional<Command> accept(const QByteArray &,quint32 now,quint32 generation);
    bool authenticated() const{return authenticated_;}
    bool locked() const{return failures_>=3;}
    quint32 acknowledged() const{return sequence_;}
private:
    QByteArray key_,challenge_;
    qint64 authDeadline_=0;
    quint32 sequence_=0;
    int failures_=0;
    bool authenticated_=false;
};
QList<QByteArray> fragments(const QByteArray &,quint16 message);
class Reassembly {
public:
    std::optional<QByteArray> receive(const QByteArray &,qint64 now);
    void reset(){data_.clear();next_=count_=0;}
private:
    QByteArray data_;
    int next_=0,count_=0;
    quint16 message_=0;
    qint64 deadline_=0;
};
}
