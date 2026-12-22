/**
 * @file CanControl.h
 * @brief State machine for confirmed bgm takeover, return and mode changes.
 */
#pragma once
#include <QByteArray>
#include <QStringList>

namespace attendant {
/**
 * @brief State machine for confirmed BGM takeover, return and mode changes.
 */
class CanControl {
  public:
    /**
     * @brief Starts an explicitly requested ownership transition and returns its CAN frames.
     * @param attendant Attendant supplied by the caller.
     * @param now Monotonic current time in milliseconds.
     * @param initialMode Initial mode supplied by the caller.
     * @return The request result.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    QStringList request(bool attendant, qint64 now, int initialMode = -1);
    /**
     * @brief Suspends the current mode before starting the confirmed mode-change handshake.
     * @param now Monotonic current time in milliseconds.
     * @return The change mode result.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    QStringList changeMode(qint64 now);
    /**
     * @brief Returns speed for this can control.
     * @param percent Requested speed percentage within the supported bounds.
     * @return The speed result.
     */
    QStringList speed(int percent) const;
    /**
     * @brief Returns accessory for this can control.
     * @param function Configured controller function code.
     * @return The accessory result.
     */
    QStringList accessory(int function) const;
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool receive(quint32 id, const QByteArray &data, qint64 now);
    /**
     * @brief Returns expired for this can control.
     * @param now Monotonic current time in milliseconds.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool expired(qint64 now) const;
    /**
     * @brief Builds a bounded joystick frame only while ownership and profile are confirmed.
     * @param x Horizontal joystick value.
     * @param y Vertical joystick value.
     * @return The joystick result.
     */
    QString joystick(int x, int y) const;
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Takes outgoing.
     * @return The take outgoing result.
     */
    QStringList takeOutgoing();
    /**
     * @brief Reports confirmed ownership rather than a pending takeover request.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool owned() const;
    /**
     * @brief Returns returning for this can control.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool returning() const;
    /**
     * @brief Reports whether a controller confirmation is still pending.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool pending() const;
    /**
     * @brief Returns mode for this can control.
     * @return The mode result.
     */
    int mode() const;

  private:
    /**
     * @brief Owner retained by this instance.
     */
    int owner_ = -1;
    /**
     * @brief Target retained by this instance.
     */
    int target_ = -1;
    /**
     * @brief Mode retained by this instance.
     */
    int mode_ = 0, requestedMode_ /**< @brief Requested mode value or retained state. */ = 0;
    /**
     * @brief Passenger mode retained by this instance.
     */
    int passengerMode_ = 0;
    /**
     * @brief Acknowledged retained by this instance.
     */
    bool acknowledged_ = false;
    /**
     * @brief Suspension acknowledged retained by this instance.
     */
    bool suspensionAcknowledged_ = false,
         waitForSuspend_ /**< @brief Wait for suspend value or retained state. */ = false;
    /**
     * @brief Profile pending retained by this instance.
     */
    bool profilePending_ = false;
    /**
     * @brief Profile acknowledged retained by this instance.
     */
    bool profileAcknowledged_ = false;
    /**
     * @brief Profile eight confirmed retained by this instance.
     */
    bool profileEightConfirmed_ = false;
    /**
     * @brief Outgoing retained by this instance.
     */
    QStringList outgoing_;
    /**
     * @brief Deadline retained by this instance.
     */
    qint64 deadline_ = 0;
};
} // namespace attendant
