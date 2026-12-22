/**
 * @file HazardBlinkCycle.h
 * @brief Timed hazard-light cycle with explicit cancellation and completion.
 */
#pragma once
#include <QObject>
#include <QTimer>
#include <functional>

namespace rnet::qt {
class HazardBlinkCycleTest;

/**
 * @brief Timed hazard-light cycle with explicit cancellation and completion.
 */
class HazardBlinkCycle final : public QObject {
    friend class HazardBlinkCycleTest;
    /**
     * @brief Interval retained by this instance.
     */
    QTimer interval_, endPulse_ /**< @brief End pulse value or retained state. */,
        watchdog_ /**< @brief Watchdog value or retained state. */;
    /**
     * @brief Interface retained by this instance.
     */
    QString interface_, error_ /**< @brief Error value or retained state. */;
    /**
     * @brief Active retained by this instance.
     */
    bool active_ = false, pending_ /**< @brief Pending value or retained state. */ = false;
    /**
     * @brief Pulse ms retained by this instance.
     */
    int pulseMs_ = 60000;
    /**
     * @brief Sender retained by this instance.
     */
    std::function<bool(bool)> sender_;
    /**
     * @brief Performs pulse for hazard blink cycle.
     */
    void pulse();
    /**
     * @brief Finishes pulse.
     */
    void finishPulse();
    /**
     * @brief Performs fail for hazard blink cycle.
     * @param message User-facing error text or fragment message identifier.
     */
    void fail(const QString &message);
    /**
     * @brief Performs changed for hazard blink cycle.
     */
    void changed();

  public:
    /**
     * @brief Constructs timed hazard-light cycle with explicit cancellation and completion.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     * @param sender Sender supplied by the caller.
     */
    explicit HazardBlinkCycle(QObject *parent, std::function<bool(bool)> sender);
    /**
     * @brief Releases the resources owned by this hazard blink cycle instance.
     */
    ~HazardBlinkCycle() override;
    /**
     * @brief Applies the supplied configuration after validation.
     * @param intervalMs Interval ms supplied by the caller.
     * @param durationMs Duration ms supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool configure(int intervalMs, int durationMs);
    /**
     * @brief Returns interval ms for this hazard blink cycle.
     * @return The interval ms result.
     */
    int intervalMs() const;
    /**
     * @brief Returns duration ms for this hazard blink cycle.
     * @return The duration ms result.
     */
    int durationMs() const;
    /**
     * @brief Starts hazard blink cycle.
     * @param interface SocketCAN interface name.
     */
    void start(const QString &interface);
    /**
     * @brief Clears active input and requires the appropriate neutral or release barrier.
     */
    void stop();
    /**
     * @brief Performs quiesce for hazard blink cycle.
     */
    void quiesce();
    /**
     * @brief Returns active for this hazard blink cycle.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool active() const;
    /**
     * @brief Reports whether a controller confirmation is still pending.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool pending() const;
    /**
     * @brief Returns interface for this hazard blink cycle.
     * @return The interface result.
     */
    QString interface() const;
    /**
     * @brief Returns error for this hazard blink cycle.
     * @return The error result.
     */
    QString error() const;
    /**
     * @brief Can pulse retained by this instance.
     */
    std::function<bool()> canPulse;
    /**
     * @brief On changed retained by this instance.
     */
    std::function<void()> onChanged;
    /**
     * @brief On event retained by this instance.
     */
    std::function<void(const QString &)> onEvent;
};
} // namespace rnet::qt
