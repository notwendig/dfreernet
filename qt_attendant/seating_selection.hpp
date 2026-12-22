#pragma once
#include <QByteArray>
#include <QtGlobal>
#include <QSet>
#include <optional>

namespace attendant {
enum class SeatAxis { Unknown=-1, Lift, Backrest, Tilt, Legrest, LegLength, RightFootplate, LeftFootplate,
                      Function5, Function6, Function7, Function8, Function9, Function10, Function11, Function12, Function13 };
SeatAxis seatAxisFromCode(unsigned code);
unsigned seatAxisCode(SeatAxis axis);
// Receive-only decoder for the captured slot-4 seating display transaction.
// These are selected function codes, never actuator position measurements.
class SeatingSelection {
public:
    SeatAxis axis() const {return axis_;}
    quint64 revision() const {return revision_;}
    unsigned pictureMask() const {return pictureMask_;}
    bool legrestDownVisible() const {return axis_!=SeatAxis::Legrest||legrestDownVisible_;}
    void reset(){axis_=pending_=SeatAxis::Unknown;pictureMask_=0;drawing_.clear();collecting_=haveSelector_=false;deadline_=0;legrestDownVisible_=true;pendingLegrestDown_.reset();}
    bool receive(quint32 id,const QByteArray &data,qint64 now);
private:
    SeatAxis axis_=SeatAxis::Unknown,pending_=SeatAxis::Unknown;
    bool collecting_=false,haveSelector_=false;
    qint64 deadline_=0;
    quint64 revision_=0;
    unsigned pictureMask_=0;
    QSet<unsigned> drawing_;
    bool legrestDownVisible_=true;
    std::optional<bool> pendingLegrestDown_;
    qint64 legrestUpdateDeadline_=0;
};
const char *seatAxisName(SeatAxis axis);
}
