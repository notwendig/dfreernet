/**
 * @file ConfigurationRead.h
 * @brief Asynchronous reader and cache manager for controller ui configuration.
 */
#pragma once
#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QTimer>

namespace attendant {
/**
 * @brief Asynchronous reader and cache manager for controller UI configuration.
 */
class ConfigurationRead final : public QObject {
    Q_OBJECT
  public:
    /**
     * @brief Constructs asynchronous reader and cache manager for controller ui configuration.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit ConfigurationRead(QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this configuration read instance.
     */
    ~ConfigurationRead() override;
    /**
     * @brief Applies the supplied configuration after validation.
     * @param helper Helper supplied by the caller.
     * @param cache Cache supplied by the caller.
     * @param fingerprint Fingerprint supplied by the caller.
     */
    void configure(const QString &helper, const QString &cache, const QString &fingerprint);
    /**
     * @brief Starts configuration read.
     */
    void start();
    /**
     * @brief Cancels configuration read.
     * @param release Release supplied by the caller.
     */
    void cancel(bool release);
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     */
    void receive(quint32 id, const QByteArray &data);
    /**
     * @brief Returns active for this configuration read.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool active() const;
    /**
     * @brief Returns permits requests for this configuration read.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool permitsRequests() const;
  signals:
    /**
     * @brief Requests frame.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     */
    void requestFrame(quint32 id, QByteArray data);
    /**
     * @brief Performs names available for configuration read.
     * @param names Names supplied by the caller.
     * @param fresh Fresh supplied by the caller.
     */
    void namesAvailable(QJsonObject names, bool fresh);
    /**
     * @brief Performs failed for configuration read.
     * @param message User-facing error text or fragment message identifier.
     */
    void failed(QString message);
    /**
     * @brief Performs changed for configuration read.
     */
    void changed();

  private:
    /**
     * @brief Process retained by this instance.
     */
    QProcess process_;
    /**
     * @brief Deadline retained by this instance.
     */
    QTimer deadline_, cancelDeadline_ /**< @brief Cancel deadline value or retained state. */;
    /**
     * @brief Helper retained by this instance.
     */
    QString helper_, cache_ /**< @brief Cache value or retained state. */,
        fingerprint_ /**< @brief Fingerprint value or retained state. */,
        job_ /**< @brief Job value or retained state. */,
        error_ /**< @brief Error value or retained state. */;
    /**
     * @brief Output retained by this instance.
     */
    QByteArray output_, errors_ /**< @brief Errors value or retained state. */;
    /**
     * @brief Active retained by this instance.
     */
    bool active_ = false, cancelled_ /**< @brief Cancelled value or retained state. */ = false,
         allowRequests_ /**< @brief Allow requests value or retained state. */ = false,
         releaseOnly_ /**< @brief Release only value or retained state. */ = false;
    /**
     * @brief Complete retained by this instance.
     */
    bool complete_ = false, released_ /**< @brief Released value or retained state. */ = false;
    /**
     * @brief Reads output.
     */
    void readOutput();
    /**
     * @brief Finishes configuration read.
     * @param code Protocol code or raw value.
     * @param status Status supplied by the caller.
     */
    void finish(int code, QProcess::ExitStatus status);
    /**
     * @brief Performs fail for configuration read.
     * @param message User-facing error text or fragment message identifier.
     */
    void fail(const QString &message);
};
} // namespace attendant
