/**
 * @file StartupConfig.h
 * @brief Bounded startup configuration exchange after verified bgm registration.
 */
#pragma once
#include <QByteArray>
#include <QString>

namespace attendant {
/**
 * @brief Bounded startup configuration exchange after verified BGM registration.
 */
class StartupConfig {
  public:
    /** @brief Supported states or choices for state. */
    enum class State { /** @brief Waiting state or value. */ Waiting,
                       /** @brief Loading state or value. */ Loading,
                       /** @brief Ready state or value. */ Ready,
                       /** @brief Failed state or value. */ Failed };
    /**
     * @brief Begins startup config.
     * @param now Monotonic current time in milliseconds.
     * @return The begin result.
     */
    QString begin(qint64 now);
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param id Protocol, parameter or resource identifier.
     * @param data Input bytes or value data for the operation.
     * @param now Monotonic current time in milliseconds.
     * @return The receive result.
     */
    QString receive(quint32 id, const QByteArray &data, qint64 now);
    /**
     * @brief Performs tick for startup config.
     * @param now Monotonic current time in milliseconds.
     */
    void tick(qint64 now);
    /**
     * @brief Discards accumulated state before a new operation.
     */
    void reset();
    /**
     * @brief Returns state for this startup config.
     * @return The state result.
     */
    State state() const;
    /**
     * @brief Returns error for this startup config.
     * @return The error result.
     */
    QString error() const;
    /**
     * @brief Returns value for this startup config.
     * @param index Item or byte position.
     * @return The value result.
     */
    QByteArray value(int index) const;

  private:
    /**
     * @brief Step retained by this instance.
     */
    int step_ = 0;
    /**
     * @brief State retained by this instance.
     */
    State state_ = State::Waiting;
    /**
     * @brief Deadline retained by this instance.
     */
    qint64 deadline_ = 0;
    /**
     * @brief Error retained by this instance.
     */
    QString error_;
    /**
     * @brief Values retained by this instance.
     */
    QByteArray values_[7];
};
} // namespace attendant
