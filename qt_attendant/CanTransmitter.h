/**
 * @file CanTransmitter.h
 * @brief Exclusive socketcan sender for validated bgm frames.
 */
#pragma once
#include "TransmitFrame.h"
#include <QByteArray>
#include <QObject>
#include <QString>
#include <cstdint>

namespace attendant {
/**
 * @brief Exclusive SocketCAN sender for validated BGM frames.
 */
class CanTransmitter : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Constructs exclusive socketcan sender for validated bgm frames.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit CanTransmitter(QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this can transmitter instance.
     */
    ~CanTransmitter() override;
    /**
     * @brief Opens can transmitter.
     * @param interface SocketCAN interface name.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool open(const QString &interface);
    /**
     * @brief Sends the validated frame through this transport.
     * @param text Input or display text.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    bool send(const QString &text);
    /**
     * @brief Closes can transmitter.
     */
    void close();
    /**
     * @brief Returns connected for this can transmitter.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool connected() const;
    /**
     * @brief Decodes a bounded archive count.
     * @return The count result.
     */
    quint64 count() const;
    /**
     * @brief Returns error for this can transmitter.
     * @return The error result.
     */
    QString error() const;
    /**
     * @brief Encodes can transmitter.
     * @param frame CAN identifier and payload to process.
     * @return The encode result.
     */
    static QByteArray encode(const TransmitFrame &frame);
  signals:
    /**
     * @brief Performs changed for can transmitter.
     */
    void changed();

  private:
    /**
     * @brief Fd retained by this instance.
     */
    int fd_ = -1, lease_ /**< @brief Lease value or retained state. */ = -1;
    /**
     * @brief Count retained by this instance.
     */
    quint64 count_ = 0;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
};
} // namespace attendant
