#pragma once
#include <QObject>
#include <QJsonObject>
#include <QProcess>
#include <QTimer>
namespace attendant {
// The child uses pipes only. Its read requests are policy-checked and sent by
// the existing BGM sender, retaining one socket owner and the power-off gate.
class ConfigurationRead final : public QObject {
    Q_OBJECT
public:
    explicit ConfigurationRead(QObject *parent=nullptr);
    ~ConfigurationRead() override;
    void configure(const QString &helper,const QString &cache,const QString &fingerprint);
    void start();
    void cancel(bool release);
    void receive(quint32 id,const QByteArray &data);
    bool active() const {return active_;}
    bool permitsRequests() const {return active_&&allowRequests_;}
signals:
    void requestFrame(quint32 id,QByteArray data);
    void namesAvailable(QJsonObject names,bool fresh);
    void failed(QString message);
    void changed();
private:
    QProcess process_;
    QTimer deadline_,cancelDeadline_;
    QString helper_,cache_,fingerprint_,job_,error_;
    QByteArray output_,errors_;
    bool active_=false,cancelled_=false,allowRequests_=false,releaseOnly_=false;
    bool complete_=false,released_=false;
    void readOutput();
    void finish(int code,QProcess::ExitStatus status);
    void fail(const QString &message);
};
}
