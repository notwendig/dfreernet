/**
 * @file CanHeartbeatIndicator.h
 * @brief Widget reporting the freshness of received can traffic.
 */
#pragma once
#include <QElapsedTimer>
#include <QWidget>

class QTimer;
struct can_frame;

namespace rnet::qt {
/**
 * @brief Widget reporting the freshness of received CAN traffic.
 */
class CanHeartbeatIndicator final : public QWidget {
    /**
     * @brief Interface down retained by this instance.
     */
    bool interfaceDown_ = false,
         socketAvailable_ /**< @brief Socket available value or retained state. */ = false;
    /**
     * @brief Timer retained by this instance.
     */
    QTimer *timer_;
    /**
     * @brief Interface retained by this instance.
     */
    QString interface_, status_ /**< @brief Status value or retained state. */;
    /**
     * @brief Enabled retained by this instance.
     */
    bool enabled_ = true;
    /**
     * @brief Timeout ms retained by this instance.
     */
    int timeoutMs_ = 1500;
    /**
     * @brief Last frame retained by this instance.
     */
    QElapsedTimer lastFrame_, animation_ /**< @brief Animation value or retained state. */;
    /**
     * @brief Refreshes can heartbeat indicator.
     */
    void refresh();

  public:
    /**
     * @brief Constructs widget reporting the freshness of received can traffic.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit CanHeartbeatIndicator(QWidget *parent = nullptr);
    /**
     * @brief Applies the supplied configuration after validation.
     * @param interface SocketCAN interface name.
     * @param enabled Enabled supplied by the caller.
     * @param timeoutMs Maximum time to wait, in milliseconds.
     */
    void configure(const QString &interface, bool enabled, int timeoutMs);
    /**
     * @brief Updates socket state.
     * @param available Available supplied by the caller.
     * @param interfaceDown Interface down supplied by the caller.
     */
    void setSocketState(bool available, bool interfaceDown = false);
    /**
     * @brief Performs observe for can heartbeat indicator.
     * @param frame CAN identifier and payload to process.
     */
    void observe(const can_frame &frame);
    /**
     * @brief Returns receiving for this can heartbeat indicator.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool receiving() const;

  protected:
    /**
     * @brief Paints the widget using its current display state.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void paintEvent(QPaintEvent *event) override;
    /**
     * @brief Performs change event for can heartbeat indicator.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;
};
} // namespace rnet::qt
