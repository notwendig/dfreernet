/**
 * @file StartupReady.h
 * @brief Collector for the required peer-readiness confirmations.
 */
#pragma once
#include <QByteArray>
#include <QStringList>

namespace attendant {
/**
 * @brief Collector for the required peer-readiness confirmations.
 */
class StartupReady {
  public:
    /** @brief Supported states or choices for state. */
    enum class State { /** @brief Waiting state or value. */ Waiting,
                       /** @brief Reading flags state or value. */ ReadingFlags,
                       /** @brief Reading mode state or value. */ ReadingMode,
                       /** @brief Waiting peers state or value. */ WaitingPeers,
                       /** @brief Ready state or value. */ Ready,
                       /** @brief Failed state or value. */ Failed };
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Begins startup ready.
     * @param now Monotonic current time in milliseconds.
     * @return The begin result.
     */
    QStringList begin(qint64 now);
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     * @return The receive result.
     */
    QStringList receive(quint32 id, const QByteArray &data, qint64 now);
    /**
     * @brief Performs tick for startup ready.
     * @param now Monotonic current time in milliseconds.
     */
    void tick(qint64 now);
    /**
     * @brief Returns state for this startup ready.
     * @return The state result.
     */
    State state() const;
    /**
     * @brief Reports whether all required readiness conditions have been verified.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool ready() const;
    /**
     * @brief Returns running for this startup ready.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool running() const;
    /**
     * @brief Returns error for this startup ready.
     * @return The error result.
     */
    QString error() const;

  private:
    /**
     * @brief Returns the advance value.
     * @return The advance result.
     */
    QStringList advance();
    /**
     * @brief State retained by this instance.
     */
    State state_ = State::Waiting;
    /**
     * @brief Initialized retained by this instance.
     */
    unsigned initialized_ = 0, readyPeers_ /**< @brief Ready peers value or retained state. */ = 0;
    /**
     * @brief Announced retained by this instance.
     */
    bool announced_ = false;
    /**
     * @brief Deadline retained by this instance.
     */
    qint64 deadline_ = 0;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
};
} // namespace attendant
