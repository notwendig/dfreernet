#pragma once
#include "seating_selection.hpp"
#include "../src/qt/rnet_distance.hpp"
#include <QObject>
#include <QJsonObject>
#include <QString>
#include <optional>

namespace attendant {
// Transport-independent contract for the single Linux/Android BGM view.
class BgmUiController : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    virtual bool attendantControl() const = 0;
    virtual int batteryPercent() const = 0;
    virtual int batteryFlashBars() const = 0;
    virtual bool batteryAlarm() const = 0;
    virtual QString canCount() const = 0;
    virtual QString canInterface() const = 0;
    virtual bool canTxAllowed() const = 0;
    virtual QString canTxCount() const = 0;
    virtual QString configuredAxisName() const = 0;
    virtual QString configuredModeName() const = 0;
    virtual QString configuredProfileName() const = 0;
    virtual bool controlSuspended() const = 0;
    virtual bool canResumeControl() const = 0;
    virtual bool controlsEnabled() const = 0;
    virtual QString detail() const = 0;
    virtual rnet::qt::RnetDistanceValue drivingDistance() const = 0;
    virtual std::optional<double> drivingSpeed(double scale) const = 0;
    virtual void endRemoteInput() = 0;
    virtual int inputLimit() const = 0;
    virtual int inputX() const = 0;
    virtual int inputY() const = 0;
    virtual bool invokeButtonFunction(int function) = 0;
    virtual bool legrestDownVisible() const = 0;
    virtual int modeNumber() const = 0;
    virtual void nextProfile() = 0;
    virtual void nextSpeed() = 0;
    virtual int outputX() const = 0;
    virtual int outputY() const = 0;
    virtual int profile() const = 0;
    virtual bool remoteInputActive() const = 0;
    virtual bool requestClose() = 0;
    virtual QJsonObject seatAvailabilityMap() const = 0;
    virtual SeatAxis seatAxis() const = 0;
    virtual QJsonObject seatDisplayMap() const = 0;
    virtual unsigned seatPictureMask() const = 0;
    virtual quint64 seatSelectionRevision() const = 0;
    virtual void setApplicationActive(bool active) = 0;
    virtual void setAxes(double x,double y) = 0;
    virtual void setControlSuspended(bool suspended) = 0;
    virtual QJsonObject softkeyConfiguration() const = 0;
    virtual bool speedRestricted() const = 0;
    virtual QString statusText() const = 0;
    virtual void stepSpeed(int direction) = 0;
    virtual void toggleDrivingControl() = 0;
    virtual bool usesIcsSeating() const = 0;
    virtual bool suspensionComplete() const { return controlSuspended()&&!attendantControl(); }
    virtual bool isRemoteClient() const { return false; }
    static bool supportsButtonFunction(int code) {
        return (code>=59&&code<=62)||(code>=11&&code<=14)||code==21||code==22;
    }
signals:
    void changed();
    void closeReady();
    void inputResetRequested();
};
}
