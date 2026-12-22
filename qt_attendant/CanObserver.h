/**
 * @file CanObserver.h
 * @brief Asynchronous observer publishing received socketcan records.
 */
#pragma once
#include <QByteArray>
#include <QObject>
#include <QPointer>

class QSocketNotifier;

namespace attendant {
/**
 * @brief Asynchronous observer publishing received SocketCAN records.
 */
class CanObserver : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Constructs asynchronous observer publishing received socketcan records.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit CanObserver(QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this can observer instance.
     */
    ~CanObserver() override;
    /**
     * @brief Opens can observer.
     * @param interface SocketCAN interface name.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool open(const QString &interface);
    /**
     * @brief Closes can observer.
     */
    void close();
    /**
     * @brief Checks interface.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool checkInterface();
    /**
     * @brief Returns connected for this can observer.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool connected() const;
    /**
     * @brief Decodes a bounded archive count.
     * @return The count result.
     */
    quint64 count() const;
    /**
     * @brief Returns error for this can observer.
     * @return The error result.
     */
    QString error() const;
  signals:
    /**
     * @brief Performs changed for can observer.
     */
    void changed();
    /**
     * @brief Performs first data frame for can observer.
     */
    void firstDataFrame();
    /**
     * @brief Performs power off requested for can observer.
     */
    void powerOffRequested();
    /**
     * @brief Performs protocol frame for can observer.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     */
    void protocolFrame(quint32 id, const QByteArray &data);
    /**
     * @brief Performs data frame for can observer.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     */
    void dataFrame(quint32 id, const QByteArray &data);

  private:
    /**
     * @brief Fd retained by this instance.
     */
    int fd_ = -1, interfaceIndex_ /**< @brief Interface index value or retained state. */ = 0;
    /**
     * @brief Received data retained by this instance.
     */
    bool receivedData_ = false;
    /**
     * @brief Count retained by this instance.
     */
    quint64 count_ = 0;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
    /**
     * @brief Notifier retained by this instance.
     */
    QPointer<QSocketNotifier> notifier_;
    /**
     * @brief Reads can observer.
     */
    void read();
};
} // namespace attendant
