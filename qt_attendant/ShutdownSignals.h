/**
 * @file ShutdownSignals.h
 * @brief Bridge from posix shutdown signals to the qt event loop.
 */
#pragma once
#include <QObject>
#include <functional>
#include <signal.h>

class QSocketNotifier;

namespace attendant {
/**
 * @brief Bridge from POSIX shutdown signals to the Qt event loop.
 */
class ShutdownSignals final : public QObject {
  public:
    /**
     * @brief Constructs bridge from posix shutdown signals to the qt event loop.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit ShutdownSignals(QObject *parent = nullptr);
    /**
     * @brief Releases the resources owned by this shutdown signals instance.
     */
    ~ShutdownSignals() override;
    /**
     * @brief Returns the install value.
     * @param closeWindow Close window supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool install(std::function<void()> closeWindow);

  private:
    /**
     * @brief Read retained by this instance.
     */
    int read_ = -1, write_ /**< @brief Write value or retained state. */ = -1;
    /**
     * @brief Installed retained by this instance.
     */
    bool installed_ = false;
    struct sigaction previousInt_{},
        previousTerm_ /**< @brief Previous term value or retained state. */ {};
    /**
     * @brief Notifier retained by this instance.
     */
    QSocketNotifier *notifier_ = nullptr;
};
} // namespace attendant
