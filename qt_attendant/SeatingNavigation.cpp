/**
 * @file SeatingNavigation.cpp
 * @brief Confirmed navigation between configured seating functions.
 */

#include "SeatingNavigation.h"
#include "SeatingSelection.h"

namespace attendant {
void SeatingNavigation::cancel() {
    busy_ = failed_ = pulsing_ = acked_ = false;
    phase_ = Phase::Forward;
    candidate_ = SeatAxis::Unknown;
    direction_ = 0;
    visited_.clear();
}

void SeatingNavigation::fail() {
    cancel();
    failed_ = true;
}

// The recorded ICS ignored 150..174 ms pulses; confirmed steps started above
// that range. Keep a bounded 250 ms horizontal pulse, independent of key hold.
void SeatingNavigation::pulse(qint64 now) {
    pulsing_ = true;
    acked_ = false;
    reply_ = SeatAxis::Unknown;
    pulseEnd_ = now + 250;
    deadline_ = now + 1000;
}

bool SeatingNavigation::start(int direction, SeatAxis current, qint64 now) {
    if (busy_ || (direction != -1 && direction != 1) || (filtered_ && allowed_.isEmpty()))
        return false;
    cancel();
    busy_ = true;
    direction_ = direction;
    previous_ = current;
    candidate_ = allowed(current) ? current : SeatAxis::Unknown;
    if (current != SeatAxis::Unknown)
        visited_.insert(int(current));
    totalEnd_ = now + 20000;
    pulse(now);
    return true;
}

void SeatingNavigation::confirm(SeatAxis axis, qint64 now) {
    if (axis == SeatAxis::Unknown)
        return;
    // A fresh completed display transaction resolves a previous timeout. It
    // never resumes a stopped pulse or retries the failed navigation command.
    if (!busy_) {
        if (failed_ && allowed(axis))
            cancel();
        return;
    }
    if (now >= deadline_ || now >= totalEnd_) {
        fail();
        if (allowed(axis))
            cancel();
        return;
    }
    if (acked_ && reply_ != axis) {
        fail();
        return;
    }
    acked_ = true;
    reply_ = axis;
}

void SeatingNavigation::tick(qint64 now) {
    if (!busy_)
        return;
    if (now >= totalEnd_ || (!acked_ && now >= deadline_)) {
        fail();
        return;
    }
    if (pulsing_) {
        if (now < pulseEnd_)
            return;
        pulsing_ = false;
        gapEnd_ = now + 100;
        return;
    }
    if (!acked_ || now < gapEnd_)
        return;
    if (phase_ == Phase::Forward && reply_ != previous_ && allowed(reply_)) {
        cancel();
        return;
    }
    if (phase_ == Phase::ReturnToMappedEnd && reply_ == candidate_) {
        if (allowed(reply_))
            cancel();
        else
            fail();
        return;
    }
    if (reply_ == previous_) {
        if (phase_ == Phase::Forward) {
            phase_ = Phase::OppositeEnd;
            direction_ = -direction_;
            visited_.clear();
            visited_.insert(int(reply_));
            pulse(now);
            return;
        }
        if (phase_ == Phase::OppositeEnd) {
            if (allowed(reply_)) {
                cancel();
                return;
            }
            if (candidate_ != SeatAxis::Unknown) {
                phase_ = Phase::ReturnToMappedEnd;
                direction_ = -direction_;
                visited_.clear();
                visited_.insert(int(reply_));
                pulse(now);
                return;
            }
        }
        fail();
        return;
    }
    if (visited_.contains(int(reply_)) || visited_.size() >= 16) {
        fail();
        return;
    }
    if (phase_ == Phase::OppositeEnd && allowed(reply_))
        candidate_ = reply_;
    visited_.insert(int(reply_));
    previous_ = reply_;
    pulse(now);
}
} // namespace attendant

namespace attendant {
void SeatingNavigation::setAllowedAxes(const QSet<int> &axes) {
    cancel();
    allowed_ = axes;
    filtered_ = true;
}

bool SeatingNavigation::busy() const {
    return busy_;
}

bool SeatingNavigation::failed() const {
    return failed_;
}

int SeatingNavigation::x() const {
    return busy_ && pulsing_ ? direction_ * 100 : 0;
}

bool SeatingNavigation::allowed(SeatAxis axis) const {
    return axis != SeatAxis::Unknown && (!filtered_ || allowed_.contains(int(axis)));
}
} // namespace attendant
