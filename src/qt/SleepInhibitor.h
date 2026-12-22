/**
 * @file SleepInhibitor.h
 * @brief Lifetime manager for logind and desktop idle-inhibition leases.
 */
#pragma once
#include <QDBusConnection>
#include <QDBusUnixFileDescriptor>
#include <QObject>
#include <QTimer>
#include <functional>

namespace rnet::qt {
/**
 * @brief Lifetime manager for logind and desktop idle-inhibition leases.
 */
class SleepInhibitor final : public QObject {
    /**
     * @brief System retained by this instance.
     */
    QDBusConnection system_, session_ /**< @brief Session value or retained state. */;
    /**
     * @brief Sleep fd retained by this instance.
     */
    QDBusUnixFileDescriptor sleepFd_;
    /**
     * @brief Retry retained by this instance.
     */
    QTimer retry_;
    /**
     * @brief Generation retained by this instance.
     */
    quint64 generation_ = 0;
    /**
     * @brief Idle cookie retained by this instance.
     */
    quint32 idleCookie_ = 0;
    /**
     * @brief Requested retained by this instance.
     */
    bool requested_ = false,
         pendingSleep_ /**< @brief Pending sleep value or retained state. */ = false,
         pendingIdle_ /**< @brief Pending idle value or retained state. */ = false,
         idleHeld_ /**< @brief Idle held value or retained state. */ = false;
    /**
     * @brief Performs acquire for sleep inhibitor.
     */
    void acquire();
    /**
     * @brief Performs acquire sleep for sleep inhibitor.
     * @param what What supplied by the caller.
     */
    void acquireSleep(const QString &what);
    /**
     * @brief Performs acquire idle for sleep inhibitor.
     */
    void acquireIdle();
    /**
     * @brief Performs changed for sleep inhibitor.
     */
    void changed();

  public:
    /**
     * @brief Constructs lifetime manager for logind and desktop idle-inhibition leases.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @param system System supplied by the caller.
     * @param session Session supplied by the caller.
     */
    explicit SleepInhibitor(QObject *parent = nullptr,
                            QDBusConnection system = QDBusConnection::systemBus(),
                            QDBusConnection session = QDBusConnection::sessionBus());
    /**
     * @brief Releases the resources owned by this sleep inhibitor instance.
     */
    ~SleepInhibitor() override;
    /**
     * @brief Applies the supplied configuration after validation.
     * @param enabled Enabled supplied by the caller.
     */
    void configure(bool enabled);
    /**
     * @brief Returns requested for this sleep inhibitor.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool requested() const;
    /**
     * @brief Returns sleep blocked for this sleep inhibitor.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool sleepBlocked() const;
    /**
     * @brief Returns idle blocked for this sleep inhibitor.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool idleBlocked() const;
    /**
     * @brief Returns status text for this sleep inhibitor.
     * @return The status text result.
     */
    QString statusText() const;
    /**
     * @brief On changed retained by this instance.
     */
    std::function<void()> onChanged;
};
} // namespace rnet::qt
