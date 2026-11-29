#pragma once
#include "seating_selection.hpp"
#include <QSet>

namespace attendant {
// Selection-only navigation: horizontal pulses, always neutral Y. A repeated
// confirmed selection identifies a clamped endpoint. Walk the opposite way
// to its confirmed endpoint to implement wrap. An optional graphic-assignment
// filter skips confirmed unassigned axes; selection pulses always keep Y zero.
class SeatingNavigation {
public:
    void setAllowedAxes(const QSet<int> &axes) {cancel();allowed_=axes;filtered_=true;}
    bool start(int direction,SeatAxis current,qint64 now);
    void confirm(SeatAxis axis,qint64 now);
    void tick(qint64 now);
    void cancel();
    bool busy() const {return busy_;}
    bool failed() const {return failed_;}
    int x() const {return busy_&&pulsing_?direction_*100:0;}
private:
    bool busy_=false,failed_=false,pulsing_=false,acked_=false,filtered_=false;
    enum class Phase {Forward,OppositeEnd,ReturnToMappedEnd};
    Phase phase_=Phase::Forward;
    int direction_=0;
    SeatAxis previous_=SeatAxis::Unknown,reply_=SeatAxis::Unknown;
    SeatAxis candidate_=SeatAxis::Unknown;
    qint64 pulseEnd_=0,deadline_=0,gapEnd_=0,totalEnd_=0;
    QSet<int> visited_;
    QSet<int> allowed_;
    bool allowed(SeatAxis axis) const {return axis!=SeatAxis::Unknown&&(!filtered_||allowed_.contains(int(axis)));}
    void pulse(qint64 now);
    void fail();
};
}
