/**
 * @file AttendantController.cpp
 * @brief Linux bgm coordinator for registration, confirmed ownership and neutral-safe input.
 */
#include "AttendantController.h"
#include "TransmitFrame.h"
#include <QCoreApplication>
#include <QUuid>

#include <QGuiApplication>
#include <algorithm>
#include <cmath>

namespace attendant {
namespace { /**
             * @brief Returns the text value.
             * @param s S supplied by the caller.
             * @return The text result.
             */

QString text(const char *s) {
    return QCoreApplication::translate("RNet", s);
}
} // namespace

AttendantController::AttendantController(QObject *parent)
    : QObject(parent),
      simulatedSerial_("SIM-" + QUuid::createUuid().toString(QUuid::Id128).left(12)),
      observer_(this), transmitter_(this) {
    connect(&transmitter_, &CanTransmitter::changed, this, [this] {
        if (!transmitter_.error().isEmpty())
            detail_ = transmitter_.error();
        emit changed();
    });
    clock_.start();
    connect(&observer_, &CanObserver::protocolFrame, this,
            [this](quint32 id, const QByteArray &data) {
                if (!txAllowed_ || powerDown_)
                    return;
                sendFrames(enrollment_.receive(id, data, clock_.elapsed()));
                if (enrollment_.configurationRequested() &&
                    startup_.state() == StartupConfig::State::Waiting)
                    sendFrames({startup_.begin(clock_.elapsed())});
                emit changed();
            });
    connect(&observer_, &CanObserver::powerOffRequested, this,
            &AttendantController::systemPowerOffRequested);
    connect(&observer_, &CanObserver::dataFrame, this, &AttendantController::receiveFrame);
    connect(&observer_, &CanObserver::dataFrame, this, [this](quint32 id, const QByteArray &data) {
        battery_.receive(id, data, clock_.elapsed());
        updateBatteryDisplay();
    });
    connect(&observer_, &CanObserver::firstDataFrame, this,
            &AttendantController::registerOnDataFrame);
    connect(&observer_, &CanObserver::changed, this, [this] {
        if (!observer_.connected()) {
            battery_.reset();
            batteryPercent_ = -1;
            // open() first closes an old socket, including on the very first
            // attempt. Only losing a previously connected observer is a fault.
            if (observing_ && observerWasConnected_)
                powerDown_ = true;
            automaticEnable_ = false;
            enrollment_.reset();
            resume_.reset();
            seating_.reset();
            remoteInputActive_ = remoteReturnRequested_ = false;
            configuration_.cancel(false);
            configurationReady_ = configurationAttempted_ = configurationFailed_ = false;
            startup_.reset();
            readiness_.reset();
            canControl_.reset();
            engine_.endSession();
            desired_ = {};
            transmitter_.close();
        }
        observerWasConnected_ = observer_.connected();
        emit changed();
    });
    timer_.setInterval(10);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, &AttendantController::pulse);
    timer_.start();
    connect(&configuration_, &ConfigurationRead::changed, this, &AttendantController::changed);
    connect(&configuration_, &ConfigurationRead::namesAvailable, this,
            [this](const QJsonObject &names, bool fresh) {
                if (!setConfiguredNames(names))
                    return;
                if (fresh) {
                    configurationReady_ = true;
                    configurationFailed_ = false;
                    detail_ = text("Configuration read; access released");
                    emit changed();
                }
            });
    connect(&configuration_, &ConfigurationRead::failed, this, [this](const QString &message) {
        configurationFailed_ = true;
        configurationReady_ = false;
        detail_ = message;
        emit changed();
    });
    connect(&configuration_, &ConfigurationRead::requestFrame, this,
            [this](quint32 id, const QByteArray &data) {
                if (!txAllowed_ || powerDown_ || !moduleReady() || canControl_.owned() ||
                    canControl_.pending() || !configuration_.permitsRequests()) {
                    configuration_.cancel(false);
                    return;
                }
                const auto identifier =
                    QString::number(id, 16).rightJustified(id > 0x7ff ? 8 : 3, '0');
                sendFrames({identifier + "#" + QString::fromLatin1(data.toHex())});
                if (!transmitter_.connected())
                    configuration_.cancel(false);
            });
}

void AttendantController::configureAutomaticStartup(int mode) {
    startupMode_ = mode == 2 ? 2 : 1;
    automaticStartupPending_ = txAllowed_ && !registrationOnly_;
}

void AttendantController::configureStartupRead(const QString &helper, const QString &cache,
                                               const QString &fingerprint) {
    configurationRequired_ = true;
    configurationReady_ = configurationAttempted_ = configurationFailed_ = false;
    configuration_.configure(helper, cache, fingerprint);
}

AttendantController::~AttendantController() {
    shutdown();
    observer_.disconnect(this);
    transmitter_.disconnect(this);
}

void AttendantController::blockLiveEnrollment() {
    configuration_.cancel(false);
    stop();
    enrollment_.reset();
    resume_.reset();
    startup_.reset();
    readiness_.reset();
    txAllowed_ = false;
    liveEnrollmentBlocked_ = true;
    detail_ = text("Live enrollment disabled after DIME error 8105");
    emit changed();
}

bool AttendantController::setEnrollmentProfile(const QJsonObject &profile) {
    if (enrollment_.configure(profile)) {
        setModuleIdentity(QByteArray::fromHex(profile.value("identity").toString().toLatin1()));
        if (!resume_.configure(profile)) {
            detail_ = text("Invalid registered BGM reference");
            return false;
        }
        return enrollment_.liveProfileReady();
    } else {
        detail_ = text("Invalid module enrollment profile");
    }
    return false;
}

void AttendantController::registerOnDataFrame() {
    if (powerDown_ || closing_ || effective().linked)
        return;
    engine_.beginSession(clock_.elapsed());
    emit changed();
}

void AttendantController::setCanInterface(const QString &name) {
    if (observer_.connected() || transmitter_.connected())
        return;
    interface_ = name.trimmed();
    emit changed();
}

bool AttendantController::advanceRequest() {
    if (desired_.request >= 2147483647u) {
        shutdown();
        detail_ = text("Control counter exhausted. Start a new session.");
        emit changed();
        return false;
    }
    ++desired_.request;
    inputDirty_ = true;
    return true;
}

void AttendantController::setAxes(double x, double y) {
    if (remoteInputActive_)
        return;
    applyAxes(x, y);
}

bool AttendantController::beginRemoteInput() {
    if (remoteInputActive_)
        return true;
    if (attendantControl() || canControl_.owned() || canControl_.pending())
        return false;
    remoteInputActive_ = true;
    remoteReturnRequested_ = false;
    if (!controlsEnabled()) {
        remoteInputActive_ = false;
        return false;
    }
    desired_.x = desired_.y = 0;
    inputDirty_ = true;
    emit changed();
    return true;
}

void AttendantController::endRemoteInput() {
    if (!remoteInputActive_)
        return;
    remoteInputActive_ = remoteReturnRequested_ = false;
    desired_.x = desired_.y = 0;
    inputDirty_ = true;
    setControlSuspended(true);
    emit changed();
}

void AttendantController::requestRemoteReturn() {
    automaticStartupPending_ = false;
    if (!remoteInputActive_)
        return;
    remoteReturnRequested_ = true;
    desired_.x = desired_.y = 0;
    desired_.hold = automaticEnable_ = false;
    inputDirty_ = true;
    engine_.stop();
    if (txAllowed_) {
        if (canControl_.owned() && !canControl_.returning())
            sendFrames(canControl_.request(false, clock_.elapsed()));
    } else {
        desired_.attendant = false;
        if (advanceRequest())
            pulse();
    }
    emit changed();
}

bool AttendantController::releaseRemoteInput() {
    if (attendantControl() || canControl_.owned() || canControl_.pending())
        return false;
    remoteInputActive_ = remoteReturnRequested_ = false;
    desired_.x = desired_.y = 0;
    desired_.hold = automaticEnable_ = false;
    inputDirty_ = true;
    emit changed();
    return true;
}

void AttendantController::setRemoteAxes(double x, double y) {
    if (remoteInputActive_)
        applyAxes(x, y);
}

void AttendantController::setRemoteSpeed(int percent) {
    if (!remoteInputActive_ || !controlsEnabled() || !attendantControl() || percent < 0 ||
        percent > 100)
        return;
    setRemoteAxes(0, 0);
    setHold(false);
    setInputLimit(percent);
    enableWhenCentered();
    if (txAllowed_)
        sendFrames(canControl_.speed(inputLimit()));
}

QJsonObject AttendantController::seatDisplayMap() const {
    if (names_.loaded())
        return names_.axisDisplays();
    if (txAllowed_ || configurationRequired_)
        return {};
    // Explicit offline demonstration only; live graphics always come from configuration.
    return {{"32", 36}, {"33", 1}, {"34", 7}, {"35", 24}, {"45", 24}, {"46", 16}, {"47", 8}};
}

QJsonObject AttendantController::seatAvailabilityMap() const {
    if (names_.loaded())
        return names_.availability();
    QJsonObject result;
    const auto displays = seatDisplayMap();
    for (auto it = displays.begin(); it != displays.end(); ++it)
        result.insert(it.key(), it.value().toInt() > 0);
    return result;
}

unsigned AttendantController::seatPictureMask() const {
    if (names_.ics())
        return txAllowed_ ? seating_.pictureMask() : 0;
    return unsigned(seatDisplayMap().value(QString::number(seatAxisCode(seatAxis()))).toInt());
}

QJsonObject AttendantController::softkeyConfiguration() const {
    if (names_.loaded())
        return names_.softkeys();
    if (txAllowed_ || configurationRequired_)
        return {};
    const QJsonArray demo{QJsonObject{{"short", 62}, {"long", 64}},
                          QJsonObject{{"short", 60}, {"long", 255}},
                          QJsonObject{{"short", 59}, {"long", modeNumber() == 1 ? 14 : 13}},
                          QJsonObject{{"short", 61}, {"long", 255}}};
    return {{"hold_ms", 1000},
            {"speed_step", 20},
            {"disabled", QJsonArray{false, false, false, false}},
            {"modes", QJsonObject{{QString::number(modeNumber() - 1), demo}}},
            {"function_names", QJsonObject()}};
}

bool AttendantController::supportsButtonFunction(int code) {
    return (code >= 59 && code <= 62) || (code >= 11 && code <= 14) || code == 21 || code == 22;
}

void AttendantController::stepSpeed(int direction) {
    if ((direction != 1 && direction != -1) || !controlsEnabled() || remoteInputActive_ ||
        (txAllowed_ && !attendantControl()))
        return;
    const int step = softkeyConfiguration().value("speed_step").toInt(20);
    setHold(false);
    setInputLimit(std::clamp(inputLimit() + direction * step, 0, 100));
    enableWhenCentered();
    if (txAllowed_)
        sendFrames(canControl_.speed(inputLimit()));
}

bool AttendantController::invokeButtonFunction(int code) {
    if (!supportsButtonFunction(code) || !controlsEnabled() || remoteInputActive_ ||
        (txAllowed_ && !attendantControl()))
        return false;
    if (code >= 11 && code <= 14) {
        if (code <= 12 || modeNumber() != code - 12)
            nextProfile();
        return true;
    }
    if (code == 21 || code == 22) {
        stepSpeed(code == 21 ? 1 : -1);
        return true;
    }
    setAxes(0, 0);
    if (txAllowed_) {
        sendFrames(canControl_.accessory(code));
        if (!transmitter_.connected())
            return false;
    }
    detail_ =
        txAllowed_ ? text("Button request sent; lamp state is not confirmed") : text("Simulation");
    emit changed();
    return true;
}

bool AttendantController::setConfiguredNames(const QJsonObject &names) {
    if (!names_.load(names))
        return false;
    if (modeNumber() == 2) {
        desired_.x = desired_.y = 0;
        inputDirty_ = true;
    }
    emit changed();
    return true;
}

void AttendantController::applyAxes(double x, double y) {
    if (!controlsEnabled()) {
        if (x == 0 && y == 0) {
            desired_.x = desired_.y = 0;
            inputDirty_ = true;
            emit changed();
        }
        return;
    }
    if (!std::isfinite(x) || !std::isfinite(y)) {
        stop();
        return;
    }
    if (modeNumber() == 2 && std::abs(x) > 50 && std::abs(desired_.x) <= 50) {
        // Live selection is confirmed only by the seating module's display
        // transaction. Never highlight a requested axis optimistically.
        if (txAllowed_)
            seating_.reset();
        else {
            const auto available = seatAvailabilityMap(), order = names_.iconOrder();
            QList<unsigned> codes;
            for (auto it = available.begin(); it != available.end(); ++it)
                if (it.value().toBool())
                    codes.append(it.key().toUInt());
            std::sort(codes.begin(), codes.end(), [&](unsigned a, unsigned b) {
                const int pa = order.value(QString::number(a)).toInt(int(a)),
                          pb = order.value(QString::number(b)).toInt(int(b));
                return pa == pb ? a < b : pa < pb;
            });
            if (!codes.isEmpty()) {
                int index = codes.indexOf(seatAxisCode(simulatedSeatAxis_));
                if (index < 0)
                    index = x > 0 ? -1 : 0;
                index = (index + (x > 0 ? 1 : codes.size() - 1) + codes.size()) % codes.size();
                simulatedSeatAxis_ = seatAxisFromCode(codes[index]);
                ++simulatedSeatRevision_;
            }
        }
    }
    if (modeNumber() == 2) {
        const auto available = seatAvailabilityMap();
        if (std::abs(x) > 50 ||
            !available.value(QString::number(seatAxisCode(seatAxis()))).toBool() ||
            seatPictureMask() == 0)
            y = 0;
        bool mapped = false;
        for (auto it = available.begin(); it != available.end(); ++it)
            mapped |= it.value().toBool();
        if (!mapped)
            x = 0;
    }
    desired_.x = std::lround(std::clamp(x, -100.0, 100.0));
    desired_.y = std::lround(std::clamp(y, -100.0, 100.0));
    inputDirty_ = true;
    pulse();
    enableWhenCentered();
}

void AttendantController::enableWhenCentered() {
    if (!automaticEnable_ || !attendantControl() || held() || std::abs(desired_.x) > 5 ||
        std::abs(desired_.y) > 5)
        return;
    setHold(false);
    setHold(true);
}

void AttendantController::toggleDrivingControl() {
    automaticStartupPending_ = false;
    if (!controlsEnabled())
        return;
    if (txAllowed_) {
        if (canControl_.pending())
            return;
        if (!transmitter_.connected())
            startCanTx();
        if (!transmitter_.connected())
            return;
        if (!canControl_.owned() && (std::abs(desired_.x) > 5 || std::abs(desired_.y) > 5)) {
            detail_ = text("Center the joystick before taking control.");
            emit changed();
            return;
        }
        engine_.stop();
        desired_.attendant = desired_.hold = automaticEnable_ = false;
        returnFailed_ = controlFailed_ = false;
        sendFrames(canControl_.request(!canControl_.owned(), clock_.elapsed()));
        emit changed();
        return;
    }
    setHold(false);
    requestControl();
    automaticEnable_ = attendantControl();
    enableWhenCentered();
}

void AttendantController::nextProfile() {
    automaticStartupPending_ = false;
    if (!controlsEnabled())
        return;
    if (txAllowed_) {
        engine_.stop();
        desired_.attendant = desired_.hold = automaticEnable_ = false;
        controlFailed_ = false;
        sendFrames(canControl_.changeMode(clock_.elapsed()));
        emit changed();
        return;
    }
    setHold(false);
    simulatedMode_ = (simulatedMode_ + 1) % 2;
    enableWhenCentered();
    emit changed();
}

void AttendantController::nextSpeed() {
    if (!controlsEnabled())
        return;
    setHold(false);
    setInputLimit(inputLimit() >= 100 ? 0 : (inputLimit() / 20 + 1) * 20);
    enableWhenCentered();
    if (txAllowed_)
        sendFrames(canControl_.speed(inputLimit()));
}

void AttendantController::toggleBenchEnable() {
    if (!controlsEnabled() || !attendantControl())
        return;
    setHold(!held());
    if (!held() && desired_.hold)
        setHold(false);
}

void AttendantController::setHold(bool hold) {
    if (hold && !controlsEnabled())
        return;
    desired_.hold = hold;
    inputDirty_ = true;
    pulse();
}

void AttendantController::requestControl() {
    if (!controlsEnabled())
        return;
    desired_.attendant = !attendantControl();
    if (advanceRequest())
        pulse();
}

void AttendantController::setPower(bool on) {
    if (!controlsEnabled())
        return;
    desired_.power = on;
    desired_.attendant = false;
    desired_.hold = false;
    if (advanceRequest())
        pulse();
}

void AttendantController::setInputLimit(int percent) {
    if (!controlsEnabled())
        return;
    desired_.limit = std::clamp(percent, 0, 100);
    inputDirty_ = true;
    pulse();
}

void AttendantController::startCanTx() {
    if (!txAllowed_ || powerDown_ || !effective().linked)
        return;
    if (transmitter_.open(interface_))
        detail_ = text("CAN transmitter ready");
    else {
        detail_ = transmitter_.error();
        enrollment_.fail(detail_);
        resume_.fail(detail_);
        canControl_.reset();
        engine_.stop(Reason::LinkLost);
    }
    emit changed();
}

void AttendantController::stopCanTx() {
    transmitter_.close();
    emit changed();
}

void AttendantController::sendFrames(const QStringList &frames) {
    if (!txAllowed_ || powerDown_)
        return;
    for (const auto &frame : frames) {
        if (!transmitter_.send(frame)) {
            enrollment_.fail(transmitter_.error());
            resume_.fail(transmitter_.error());
            canControl_.reset();
            engine_.stop();
            automaticEnable_ = false;
            desired_.attendant = desired_.hold = false;
            break;
        }
    }
}

void AttendantController::receiveFrame(quint32 id, const QByteArray &data) {
    if (!txAllowed_)
        return;
    if (powerDown_ && id != 0x00c)
        return;
    if (id == 0x00c && data.isEmpty())
        powerDown_ = false;
    if (!effective().linked && id != 0)
        registerOnDataFrame();
    if (id == 0x00c && data.isEmpty()) {
        remoteInputActive_ = remoteReturnRequested_ = false;
        resume_.reset();
        seating_.reset();
        configuration_.cancel(false);
        configurationReady_ = configurationAttempted_ = configurationFailed_ = false;
        if (controlSuspended_)
            suspendReturnConfirmed_ = true;
        returnFailed_ = controlFailed_ = false;
        canControl_.reset();
        stop();
        startup_.reset();
        readiness_.reset();
        enrollment_.boot(clock_.elapsed());
        if (enrollment_.configured())
            startCanTx();
        return;
    }
    if (id == 0 && data.isEmpty()) {
        systemPowerOffRequested();
        return;
    }
    if (seating_.receive(id, data, clock_.elapsed())) {
        // Never carry a held movement into a newly selected or unknown axis.
        if (modeNumber() == 2) {
            desired_.y = 0;
            inputDirty_ = true;
        }
        emit changed();
    }
    configuration_.receive(id, data);
    // On a running bus, verify the existing assignment by reads. This path
    // never restarts discovery, initializes peer readiness or transfers tables.
    if (!closing_ && !enrollment_.started() && resume_.configured() && !resume_.started())
        resume_.begin(clock_.elapsed());
    const bool wasResumed = resume_.ready();
    const auto resumeFrames = resume_.receive(id, data, clock_.elapsed());
    if (!resumeFrames.isEmpty() && !transmitter_.connected() && resume_.running())
        startCanTx();
    if (transmitter_.connected())
        sendFrames(resumeFrames);
    if (!wasResumed && resume_.ready())
        detail_ = text("Registered BGM verified; takeover is available");
    if (resume_.state() == RegisteredResume::State::Failed)
        detail_ = QCoreApplication::translate("RNet", resume_.error().toUtf8().constData());
    if (id == 0x1fb00000 && data.size() == 8 && !moduleIdentity_.isEmpty() &&
        data != moduleIdentity_) {
        stop();
        startup_.reset();
        readiness_.reset();
        enrollment_.fail(text("Slot 0 contains another device"));
        detail_ = text("Slot 0 contains another device");
        emit changed();
        return;
    }
    const auto nextRequest = startup_.receive(id, data, clock_.elapsed());
    if (!nextRequest.isEmpty())
        sendFrames({nextRequest});
    if (enrollment_.registeredRestart() && startup_.state() == StartupConfig::State::Ready) {
        if (readiness_.state() == StartupReady::State::Waiting)
            sendFrames(readiness_.begin(clock_.elapsed()));
        sendFrames(readiness_.receive(id, data, clock_.elapsed()));
    }
    if (id == 0x02000000 && moduleReady()) {
        stop();
        enrollment_.fail(text("Another device is sending joystick slot 0"));
        detail_ = text("Another device is sending joystick slot 0");
        return;
    }
    if (id == 0x063 || id == 0x00e || id == 0x03c30f0f)
        lastControllerFrame_ = clock_.elapsed();
    bool controlChanged = false;
    if (moduleReady()) {
        const bool returning = canControl_.returning();
        controlChanged = canControl_.receive(id, data, clock_.elapsed());
        sendFrames(canControl_.takeOutgoing());
        if (controlChanged && returning && !canControl_.owned() && !canControl_.pending())
            closeReturnConfirmed_ = true;
        if (controlChanged && controlSuspended_ && !canControl_.owned() && !canControl_.pending() &&
            enrollment_.error().isEmpty())
            suspendReturnConfirmed_ = true;
    }
    if (controlChanged) {
        const bool owns = canControl_.owned();
        engine_.stop();
        if ((closing_ || controlSuspended_ || remoteReturnRequested_) && owns) {
            sendFrames(canControl_.request(false, clock_.elapsed()));
            emit changed();
            return;
        }
        desired_.hold = false;
        desired_.attendant = owns;
        automaticEnable_ = owns;
        if (advanceRequest())
            pulse();
        enableWhenCentered();
        if (owns)
            sendFrames(canControl_.speed(inputLimit()));
        emit changed();
    }
}

void AttendantController::stop() {
    remoteInputActive_ = remoteReturnRequested_ = false;
    if (txAllowed_ && canControl_.owned())
        sendFrames(canControl_.request(false, clock_.elapsed()));
    canControl_.reset();
    automaticEnable_ = false;
    transmitter_.close();
    desired_.x = desired_.y = 0;
    desired_.hold = false;
    desired_.attendant = false;
    advanceRequest();
    engine_.stop();
    emit changed();
}

void AttendantController::pulse() {
    updateBatteryDisplay();
    const auto time = clock_.elapsed();
    if (observing_ && observer_.connected() && time - lastObserverCheck_ >= 250) {
        lastObserverCheck_ = time;
        observer_.checkInterface();
    }
    if (observing_ && !observer_.connected() && time - lastObserverRetry_ >= 1000) {
        lastObserverRetry_ = time;
        observer_.open(interface_);
    }
    if (effective().linked) {
        if (inputDirty_) {
            inputDirty_ = false;
            engine_.apply(desired_, clock_.elapsed());
        } else
            engine_.tick(clock_.elapsed());
    }
    if (txAllowed_) {
        const auto now = clock_.elapsed();
        if (configurationRequired_ && moduleReady() && !configurationAttempted_ &&
            !configuration_.active() && !powerDown_ && !closing_ && !canControl_.owned() &&
            !canControl_.pending()) {
            configurationAttempted_ = true;
            configurationFailed_ = false;
            configuration_.start();
        }
        sendFrames(resume_.tick(now));
        if (resume_.state() == RegisteredResume::State::Failed) {
            if (transmitter_.connected())
                stop();
            detail_ = QCoreApplication::translate("RNet", resume_.error().toUtf8().constData());
        }
        sendFrames(enrollment_.tick(now));
        if (enrollment_.configurationRequested() &&
            startup_.state() == StartupConfig::State::Waiting)
            sendFrames({startup_.begin(now)});
        if (!enrollment_.error().isEmpty() && transmitter_.connected()) {
            stop();
            detail_ = QCoreApplication::translate("RNet", enrollment_.error().toUtf8().constData());
        }
        startup_.tick(now);
        readiness_.tick(now);
        if (readiness_.state() == StartupReady::State::Failed && transmitter_.connected()) {
            stop();
            detail_ = QCoreApplication::translate("RNet", readiness_.error().toUtf8().constData());
        }
        if (startup_.state() == StartupConfig::State::Failed && transmitter_.connected()) {
            stop();
            detail_ = QCoreApplication::translate("RNet", startup_.error().toUtf8().constData());
        }
        if (canControl_.owned() && effective().reason == Reason::Timeout) {
            sendFrames(canControl_.request(false, now));
            desired_.attendant = desired_.hold = automaticEnable_ = false;
        }
        if (canControl_.expired(now) && canControl_.returning())
            returnFailed_ = true;
        if (canControl_.expired(now) ||
            (canControl_.owned() &&
             (lastControllerFrame_ < 0 || now - lastControllerFrame_ > 500))) {
            controlFailed_ = true;
            stop();
            detail_ = text("CAN control confirmation timed out");
        } else if (canControl_.owned()) {
            sendFrames({canControl_.joystick(outputX(), outputY())});
        }
    }
    // One startup takeover only, after verified registration and a fresh
    // configuration read. It also works in the tray, with neutral input.
    if (remoteInputActive_)
        automaticStartupPending_ = false;
    if (automaticStartupPending_ && configurationRequired_ && configurationReady_ &&
        remoteControlsAvailable() && !attendantControl() && desired_.x == 0 && desired_.y == 0 &&
        !controlFailed_ && !returnFailed_) {
        automaticStartupPending_ = false; // No retry after rejection/timeout.
        if (!transmitter_.connected())
            startCanTx();
        if (transmitter_.connected()) {
            desired_.x = desired_.y = 0;
            desired_.attendant = desired_.hold = automaticEnable_ = false;
            engine_.stop();
            if (advanceRequest())
                sendFrames(canControl_.request(true, time, startupMode_ - 1));
        }
    }
    if (closing_ && ((!configuration_.active() && !canControl_.owned() && !canControl_.pending()) ||
                     clock_.elapsed() >= closeDeadline_)) {
        if (!closeReturnConfirmed_ || returnFailed_ || canControl_.owned() || canControl_.pending())
            qWarning("Controller did not confirm return before closing; output stopped.");
        shutdown();
        emit closeReady();
        return;
    }
    emit changed();
}

void AttendantController::observeCan() {
    observing_ = true;
    lastObserverRetry_ = clock_.elapsed();
    detail_.clear();
    if (!observer_.open(interface_))
        detail_ = observer_.error();
    emit changed();
}

void AttendantController::stopCanObservation() {
    observing_ = false;
    observer_.close();
    emit changed();
}

void AttendantController::setApplicationActive(bool active) {
    if (active_ == active)
        return;
    active_ = active;
    if (remoteInputActive_) {
        emit changed();
        return;
    }
    // Focus is not a control-return request. Preserve the session and settings,
    // but never carry a displaced joystick into or out of the background.
    desired_.x = desired_.y = 0;
    inputDirty_ = true;
    pulse();
    emit changed();
}

void AttendantController::setControlSuspended(bool suspended) {
    if (suspended)
        automaticStartupPending_ = false;
    if (closing_ || controlSuspended_ == suspended)
        return;
    // A delayed takeover/mode confirmation must finish its return before the
    // pause can be lifted. Never revive a request issued before suspension.
    if (!suspended && !canResumeControl())
        return;
    if (suspended)
        remoteInputActive_ = remoteReturnRequested_ = false;
    if (suspended)
        suspendReturnConfirmed_ = !txAllowed_ || (!canControl_.owned() && !canControl_.pending());
    controlSuspended_ = suspended;
    desired_.x = desired_.y = 0;
    desired_.attendant = desired_.hold = automaticEnable_ = false;
    engine_.stop(Reason::Passenger);
    if (advanceRequest() && suspended && txAllowed_ && canControl_.owned())
        sendFrames(canControl_.request(false, clock_.elapsed()));
    pulse();
    emit changed();
}

bool AttendantController::requestClose() {
    if (configuration_.active()) {
        if (!closing_) {
            closing_ = true;
            closeReturnConfirmed_ = true;
            closeDeadline_ = clock_.elapsed() + 5000;
            configuration_.cancel(true);
        }
        emit changed();
        return false;
    }
    if (!txAllowed_ || (!canControl_.owned() && !canControl_.pending())) {
        shutdown();
        return true;
    }
    if (!closing_) {
        closing_ = true;
        closeReturnConfirmed_ = false;
        closeDeadline_ = clock_.elapsed() + 5000;
        desired_.x = desired_.y = 0;
        desired_.attendant = desired_.hold = automaticEnable_ = false;
        engine_.stop();
        if (canControl_.owned())
            sendFrames(canControl_.request(false, clock_.elapsed()));
        emit changed();
    }
    return false;
}

void AttendantController::systemPowerOffRequested() {
    battery_.powerOff();
    batteryPercent_ = -1;
    remoteInputActive_ = remoteReturnRequested_ = false;
    powerDown_ = true;
    if (controlSuspended_)
        suspendReturnConfirmed_ = true;
    enrollment_.reset();
    resume_.reset();
    seating_.reset();
    configuration_.cancel(false);
    configurationReady_ = configurationAttempted_ = configurationFailed_ = false;
    startup_.reset();
    readiness_.reset();
    canControl_.reset();
    transmitter_.close();
    desired_.x = desired_.y = 0;
    desired_.attendant = desired_.hold = automaticEnable_ = inputDirty_ = false;
    engine_.endSession();
    detail_ = text("CAN system stopped");
    emit changed();
}

void AttendantController::updateBatteryDisplay() {
    const int value = battery_.percent(clock_.elapsed());
    if (value == batteryPercent_)
        return;
    batteryPercent_ = value;
    emit changed();
}

void AttendantController::shutdown() {
    observing_ = false;
    configuration_.cancel(false);
    sendFrames(resume_.cancel());
    stop();
    transmitter_.close();
    timer_.stop();
    engine_.endSession();
    observer_.close();
}

QString AttendantController::statusText() const {
    if (closing_)
        return text("Returning control before closing");
    if (!observer_.error().isEmpty())
        return text("CAN interface is missing or down.");
    if (powerDown_)
        return text("Waiting for system power-on");
    if (observing_ && !txAllowed_)
        return text("CAN monitor; controls disabled");
    if (liveEnrollmentBlocked_)
        return text("Live enrollment disabled after DIME error 8105");
    const auto &s = effective();
    if (!s.linked)
        return text("Waiting for CAN data");
    if (txAllowed_ && resume_.running())
        return text("Verifying registered BGM");
    if (txAllowed_ && resume_.state() == RegisteredResume::State::Failed)
        return text("Registered BGM could not be verified");
    if (txAllowed_ && !enrollment_.error().isEmpty())
        return text("Module registration failed");
    if (txAllowed_ && !resume_.ready() && startup_.state() == StartupConfig::State::Waiting) {
        if (enrollment_.running())
            return text("Module registration in progress");
        if (enrollment_.configured() && !enrollment_.started())
            return text("CAN active; keep the app open and restart the system");
        return enrollment_.configured() ? text("Waiting for system power-on")
                                        : text("Module enrollment profile is missing");
    }
    if (txAllowed_ && startup_.state() == StartupConfig::State::Loading)
        return text("Loading module configuration");
    if (txAllowed_ && startup_.state() == StartupConfig::State::Failed)
        return text("Module configuration failed");
    if (txAllowed_ && enrollment_.running())
        return text("Module registration in progress");
    if (txAllowed_ && readiness_.state() == StartupReady::State::Failed)
        return text("Module readiness failed");
    if (txAllowed_ && readiness_.running())
        return text("Waiting for module readiness");
    if (txAllowed_ && !enrollment_.registeredRestart() && enrollment_.complete())
        return text("Registration transfer complete; restart the system");
    if (configurationRequired_ && moduleReady() && !configurationReady_) {
        if (configurationFailed_)
            return text("Configuration read failed");
        return text(configuration_.active() ? "Reading configured names"
                                            : "Waiting to read configuration");
    }
    if (txAllowed_ && returnFailed_)
        return text("Return to passenger not confirmed");
    if (txAllowed_ && controlFailed_)
        return text("CAN control confirmation timed out");
    if (txAllowed_ && canControl_.returning())
        return text("Waiting for passenger mode confirmation");
    if (txAllowed_ && canControl_.pending())
        return text("Waiting for CAN control confirmation");
    if (controlSuspended_)
        return text("Control suspended");
    if (txAllowed_ && canControl_.owned())
        return text("CAN control confirmed");
    if (txAllowed_ && resume_.ready())
        return text("Registered BGM active; takeover is available");
    if (txAllowed_ && readiness_.ready())
        return text("Module ready; passenger has control");
    if (!s.power)
        return text("Virtual module off");
    switch (s.reason) {
    case Reason::CenterFirst:
        return text("Center the joystick before taking control.");
    case Reason::ReleaseFirst:
        return text("Release the enable button, then center the joystick.");
    case Reason::Timeout:
        return text("Input timed out · neutral · take control again");
    case Reason::LinkLost:
        return text("Connection lost · neutral");
    case Reason::FocusLost:
        return text("App inactive · neutral");
    case Reason::LimitChanged:
        return text("Input limit changed · release and re-enable");
    default:
        break;
    }
    if (s.attendant && s.held)
        return text("Attendant input enabled · simulation");
    return s.attendant ? text("Virtual attendant has control")
                       : text("Virtual passenger has control");
}

} // namespace attendant

namespace attendant {
QString AttendantController::benchSerial() const {
    return txAllowed_ ? (moduleReady() ? QString::fromLatin1(moduleIdentity_.toHex()) : QString())
                      : (engine_.state().linked ? simulatedSerial_ : QString());
}

QString AttendantController::detail() const {
    return detail_;
}

bool AttendantController::powered() const {
    return effective().power;
}

bool AttendantController::attendantControl() const {
    return effective().attendant;
}

bool AttendantController::held() const {
    return effective().held;
}

bool AttendantController::remoteControlsAvailable() const {
    return (!configurationRequired_ || configurationReady_) && !controlSuspended_ && !closing_ &&
           !powerDown_ && !registrationOnly_ && !liveEnrollmentBlocked_ && effective().linked &&
           (!txAllowed_ || (moduleReady() && !canControl_.pending()));
}

bool AttendantController::controlsEnabled() const {
    return remoteControlsAvailable() && (active_ || remoteInputActive_);
}

bool AttendantController::remoteInputActive() const {
    return remoteInputActive_;
}

bool AttendantController::controlSuspended() const {
    return controlSuspended_;
}

bool AttendantController::canResumeControl() const {
    return !closing_ && (!controlSuspended_ || suspendReturnConfirmed_) &&
           (!txAllowed_ || (!canControl_.pending() && !canControl_.owned()));
}

bool AttendantController::suspensionComplete() const {
    return controlSuspended_ && suspendReturnConfirmed_;
}

int AttendantController::profile() const {
    return 8;
}

int AttendantController::modeNumber() const {
    return txAllowed_ ? canControl_.mode() + 1 : simulatedMode_ + 1;
}

SeatAxis AttendantController::seatAxis() const {
    return txAllowed_ ? seating_.axis() : simulatedSeatAxis_;
}

quint64 AttendantController::seatSelectionRevision() const {
    return txAllowed_ ? seating_.revision() : simulatedSeatRevision_;
}

QString AttendantController::configuredModeName() const {
    return names_.mode(modeNumber());
}

QString AttendantController::configuredProfileName() const {
    return names_.profile(profile());
}

QString AttendantController::configuredAxisName() const {
    return names_.axis(seatAxisCode(seatAxis()));
}

bool AttendantController::usesIcsSeating() const {
    return names_.ics();
}

int AttendantController::inputX() const {
    return desired_.x;
}

int AttendantController::inputY() const {
    return desired_.y;
}

int AttendantController::outputX() const {
    return effective().x;
}

int AttendantController::outputY() const {
    return effective().y;
}

int AttendantController::inputLimit() const {
    return desired_.limit;
}

int AttendantController::batteryPercent() const {
    return batteryPercent_;
}

QString AttendantController::canInterface() const {
    return interface_;
}

bool AttendantController::canConnected() const {
    return observer_.connected();
}

QString AttendantController::canCount() const {
    return QString::number(observer_.count());
}

bool AttendantController::canTxAllowed() const {
    return txAllowed_;
}

bool AttendantController::canTxConnected() const {
    return transmitter_.connected();
}

QString AttendantController::canTxCount() const {
    return QString::number(transmitter_.count());
}

void AttendantController::requestInitialEnrollment() {
    enrollment_.requestInitialEnrollment();
}

void AttendantController::setModuleIdentity(const QByteArray &identity) {
    if (identity.size() == 8)
        moduleIdentity_ = identity;
}

void AttendantController::setRegistrationOnly(bool enabled) {
    registrationOnly_ = enabled;
}

void AttendantController::allowCanTx(bool allowed) {
    txAllowed_ = allowed;
}

Q_INVOKABLE void AttendantController::chooseLanguage(const QString &language) {
    emit languageRequested(language);
}

bool AttendantController::moduleReady() const {
    return enrollment_.error().isEmpty() &&
           (resume_.ready() || (readiness_.ready() && enrollment_.complete() &&
                                startup_.state() == StartupConfig::State::Ready));
}

const State &AttendantController::effective() const {
    return engine_.state();
}
} // namespace attendant
