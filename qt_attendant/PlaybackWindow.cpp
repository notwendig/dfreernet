/**
 * @file PlaybackWindow.cpp
 * @brief Offline can playback window with traffic and seat visualization.
 */
#include "PlaybackWindow.h"
#include "ui_playback_window.h"
#include <QEvent>
#include <QShortcut>
#include <QSignalBlocker>
#include <algorithm>
#include <cmath>

namespace attendant {
namespace {
/**
 * @brief Returns the text value.
 * @param value Value to read, display or apply.
 * @return The text result.
 */
QString text(const char *value) {
    return QCoreApplication::translate("RNet", value);
}

/**
 * @brief Returns the time label value.
 * @param seconds Seconds supplied by the caller.
 * @return The time label result.
 */
QString timeLabel(double seconds) {
    return QString("%1:%2")
        .arg(int(seconds / 60))
        .arg(int(std::fmod(seconds, 60)), 2, 10, QChar('0'));
}
} // namespace

PlaybackWindow::PlaybackWindow(const CapturePlayback &capture, QWidget *parent)
    : QWidget(parent), ui_(std::make_unique<Ui::PlaybackWindow>()), capture_(capture) {
    ui_->setupUi(this);
    ui_->joystickPad->setEnabled(false);
    ui_->playbackSpeed->addItems({"0.5×", "1×", "2×", "4×"});
    ui_->playbackSpeed->setCurrentIndex(1);
    connect(ui_->playPause, &QPushButton::clicked, this, &PlaybackWindow::togglePlaying);
    connect(ui_->previousEvent, &QPushButton::clicked, this, [this] { jump(-1); });
    connect(ui_->nextEvent, &QPushButton::clicked, this, [this] { jump(1); });
    connect(ui_->playbackTimeline, &QSlider::sliderPressed, &timer_, &QTimer::stop);
    connect(ui_->playbackTimeline, &QSlider::valueChanged, this, [this](int value) {
        timer_.stop();
        seek(capture_.duration * value / 100000);
    });
    connect(ui_->playbackSpeed, &QComboBox::currentIndexChanged, this, [this](int index) {
        rate_ = index == 0 ? 0.5 : double(1 << (index - 1));
        elapsed_.restart();
    });
    timer_.setInterval(30);
    connect(&timer_, &QTimer::timeout, this, [this] {
        seek(position_ + elapsed_.restart() / 1000.0 * rate_);
        if (position_ >= capture_.duration) {
            timer_.stop();
            refresh();
        }
    });
    auto shortcut = [this](const QKeySequence &key, auto callback) {
        connect(new QShortcut(key, this), &QShortcut::activated, this, callback);
    };
    shortcut(Qt::Key_Space, [this] { togglePlaying(); });
    shortcut(Qt::Key_Left, [this] {
        timer_.stop();
        seek(position_ - 5);
    });
    shortcut(Qt::Key_Right, [this] {
        timer_.stop();
        seek(position_ + 5);
    });
    shortcut(Qt::Key_Home, [this] {
        timer_.stop();
        seek(0);
    });
    shortcut(Qt::Key_End, [this] {
        timer_.stop();
        seek(capture_.duration);
    });
    seek(0);
}

PlaybackWindow::~PlaybackWindow() = default;

QVariantMap PlaybackWindow::current() const {
    return index_ >= 0 ? capture_.events[index_].toMap() : QVariantMap();
}

void PlaybackWindow::seek(double seconds) {
    if (!std::isfinite(seconds))
        seconds = 0;
    position_ = std::clamp(seconds, 0.0, capture_.duration);
    auto end = std::upper_bound(
        capture_.events.cbegin(), capture_.events.cend(), position_,
        [](double t, const QVariant &value) { return t < value.toMap().value("time").toDouble(); });
    index_ = int(end - capture_.events.cbegin()) - 1;
    elapsed_.restart();
    refresh();
}

void PlaybackWindow::togglePlaying() {
    if (timer_.isActive())
        timer_.stop();
    else {
        if (position_ >= capture_.duration)
            seek(0);
        elapsed_.restart();
        timer_.start();
    }
    refresh();
}

void PlaybackWindow::jump(int direction) {
    timer_.stop();
    for (int i = index_ + direction; i >= 0 && i < capture_.events.size(); i += direction) {
        const auto event = capture_.events[i].toMap();
        if (event.value("phase").toString() != "Joystick" &&
            std::abs(event.value("time").toDouble() - position_) > 0.001) {
            seek(event.value("time").toDouble());
            return;
        }
    }
    seek(direction < 0 ? 0 : capture_.duration);
}

void PlaybackWindow::refresh() {
    const auto event = current();
    setWindowTitle(text("Offline capture playback"));
    ui_->titleLabel->setText(text("Capture analysis"));
    ui_->offlineLabel->setText(text("Offline"));
    const auto phase = event.value("phase", "Start").toString();
    ui_->phaseLabel->setText(text(phase.toUtf8().constData()));
    ui_->slotCaption->setText(text("Confirmed control slot"));
    const int owner = event.value("owner", -1).toInt();
    ui_->slotLabel->setText(owner < 0 ? QString::fromUtf8("—") : QString::number(owner));
    ui_->joystickPad->setDisplayAxes(event.value("x").toDouble(), event.value("y").toDouble());
    ui_->axesLabel->setText(
        QString("X %1    Y %2").arg(event.value("x", 0).toInt()).arg(event.value("y", 0).toInt()));
    ui_->modeLabel->setText(text("Mode/profile byte") + "  " +
                            event.value("selection", QString::fromUtf8("—")).toString());
    ui_->identityCaption->setText(text("Enumerated identity"));
    ui_->identityLabel->setText(event.value("serial", QString::fromUtf8("—")).toString());
    ui_->positionLabel->setText(timeLabel(position_));
    ui_->durationLabel->setText(timeLabel(capture_.duration));
    const QSignalBlocker block(ui_->playbackTimeline);
    ui_->playbackTimeline->setValue(
        capture_.duration > 0 ? int(position_ / capture_.duration * 100000) : 0);
    ui_->playbackTimeline->setAccessibleName(text("Position"));
    ui_->previousEvent->setText(text("Previous"));
    ui_->previousEvent->setEnabled(position_ > 0);
    ui_->nextEvent->setText(text("Next"));
    ui_->nextEvent->setEnabled(position_ < capture_.duration);
    ui_->playPause->setText(text(timer_.isActive() ? "Pause" : "Play"));
    ui_->playbackSpeed->setAccessibleName(text("Playback speed"));
    ui_->hintLabel->setText(text("Space: play / pause · Arrow keys: ±5 seconds"));
}

void PlaybackWindow::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange)
        refresh();
}
} // namespace attendant

namespace attendant {
double PlaybackWindow::position() const {
    return position_;
}
} // namespace attendant
