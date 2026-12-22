/**
 * @file SeatingNavigation.h
 * @brief Confirmed navigation between configured seating functions.
 */
#pragma once
#include "seating_selection.h"
#include <QSet>

namespace attendant {
/**
 * @brief Confirmed navigation between configured seating functions.
 */
class SeatingNavigation {
  public:
    /**
     * @brief Updates allowed axes.
     * @param axes Axes supplied by the caller.
     */
    void setAllowedAxes(const QSet<int> &axes);
    /**
     * @brief Starts seating navigation.
     * @param direction Direction supplied by the caller.
     * @param current Current supplied by the caller.
     * @param now Monotonic current time in milliseconds.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool start(int direction, SeatAxis current, qint64 now);
    /**
     * @brief Performs confirm for seating navigation.
     * @param axis Confirmed or requested seating axis.
     * @param now Monotonic current time in milliseconds.
     */
    void confirm(SeatAxis axis, qint64 now);
    /**
     * @brief Performs tick for seating navigation.
     * @param now Monotonic current time in milliseconds.
     */
    void tick(qint64 now);
    /**
     * @brief Cancels seating navigation.
     */
    void cancel();
    /**
     * @brief Returns busy for this seating navigation.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool busy() const;
    /**
     * @brief Returns failed for this seating navigation.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool failed() const;
    /**
     * @brief Returns x for this seating navigation.
     * @return The x result.
     */
    int x() const;

  private:
    /**
     * @brief Busy retained by this instance.
     */
    bool busy_ = false, failed_ /**< @brief Failed value or retained state. */ = false,
         pulsing_ /**< @brief Pulsing value or retained state. */ = false,
         acked_ /**< @brief Acked value or retained state. */ = false,
         filtered_ /**< @brief Filtered value or retained state. */ = false;
    /** @brief Supported states or choices for phase. */
    enum class Phase { /** @brief Forward state or value. */ Forward,
                       /** @brief Opposite end state or value. */ OppositeEnd,
                       /** @brief Return to mapped end state or value. */ ReturnToMappedEnd };
    /**
     * @brief Phase retained by this instance.
     */
    Phase phase_ = Phase::Forward;
    /**
     * @brief Direction retained by this instance.
     */
    int direction_ = 0;
    /**
     * @brief Previous retained by this instance.
     */
    SeatAxis previous_ = SeatAxis::Unknown,
             reply_ /**< @brief Reply value or retained state. */ = SeatAxis::Unknown;
    /**
     * @brief Candidate retained by this instance.
     */
    SeatAxis candidate_ = SeatAxis::Unknown;
    /**
     * @brief Pulse end retained by this instance.
     */
    qint64 pulseEnd_ = 0, deadline_ /**< @brief Deadline value or retained state. */ = 0,
           gapEnd_ /**< @brief Gap end value or retained state. */ = 0,
           totalEnd_ /**< @brief Total end value or retained state. */ = 0;
    /**
     * @brief Visited retained by this instance.
     */
    QSet<int> visited_;
    /**
     * @brief Allowed retained by this instance.
     */
    QSet<int> allowed_;
    /**
     * @brief Returns allowed for this seating navigation.
     * @param axis Confirmed or requested seating axis.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool allowed(SeatAxis axis) const;
    /**
     * @brief Performs pulse for seating navigation.
     * @param now Monotonic current time in milliseconds.
     */
    void pulse(qint64 now);
    /**
     * @brief Performs fail for seating navigation.
     */
    void fail();
};
} // namespace attendant
