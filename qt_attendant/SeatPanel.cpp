/**
 * @file SeatPanel.cpp
 * @brief Seat-function selection and hold-to-move controls.
 */
#include "SeatPanel.h"
#include "HotkeyLabel.h"
#include "SeatingSelection.h"
#include "hotkey_hint.h"
#include "ui_seat_panel.h"
#include <QApplication>
#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>

namespace attendant {
namespace { /**
             * @brief Returns the text value.
             * @param value Value to read, display or apply.
             * @return The text result.
             */

QString text(const char *value) {
    return QCoreApplication::translate("RNet", value);
}
} // namespace

SeatPanel::SeatPanel(QWidget *parent) : QWidget(parent), ui_(std::make_unique<Ui::SeatPanel>()) {
    ui_->setupUi(this);
    qApp->installEventFilter(this);
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget *, QWidget *now) {
        // Selection temporarily disables every seat button. Losing widget
        // focus inside the still-active window must not cancel its pulse.
        const bool selectingHere = navigation_.busy() && QApplication::activeWindow() == window() &&
                                   (!now || now->window() == window());
        if (!cursorKeys_.isEmpty() && !selectingHere)
            cancelInput();
    });
    for (auto *button :
         {ui_->seatPreviousButton, ui_->seatNextButton, ui_->seatUpButton, ui_->seatDownButton}) {
        connect(button, &QPushButton::pressed, this, [this, button] {
            const double x = button == ui_->seatPreviousButton ? -100
                             : button == ui_->seatNextButton   ? 100
                                                               : 0;
            const double y = button == ui_->seatUpButton     ? 100
                             : button == ui_->seatDownButton ? -100
                                                             : 0;
            begin(button, x, y);
        });
        connect(button, &QPushButton::released, this, [this, button] {
            if (heldButton_ == button && y_ != 0)
                cancelInput();
        });
    }
    clock_.start();
    heartbeat_.setInterval(50);
    heartbeat_.setTimerType(Qt::PreciseTimer);
    connect(&heartbeat_, &QTimer::timeout, this, [this] {
        const bool navigating = navigation_.busy() || (heldButton_ && y_ == 0);
        navigation_.tick(clock_.elapsed());
        if (navigating) {
            x_ = navigation_.x();
            if (!navigation_.busy())
                heldButton_.clear();
            refresh();
        }
        if (heldButton_ && y_ != 0 && !heldButton_->isDown())
            cancelInput();
        if (isEnabled() || !active_)
            emit inputRequested(active_ && isEnabled() ? x_ : 0, active_ && isEnabled() ? y_ : 0);
    });
    navigation_.setAllowedAxes({});
    heartbeat_.start();
    refresh();
}

SeatPanel::~SeatPanel() = default;

bool SeatPanel::loadReferenceArtwork(const QString &directory) {
    return ui_->seatView->loadReferenceArtwork(directory);
}

void SeatPanel::begin(QPushButton *button, double x, double y) {
    if (!active_ || !isEnabled() ||
        (y != 0 &&
         (!available_.value(QString::number(seatAxisCode(axis_))).toBool() || picture() == 0)))
        return;
    if (heldButton_) {
        cancelInput();
        return;
    }
    heldButton_ = button;
    x_ = x;
    y_ = y;
    if (x != 0) {
        if (!navigation_.start(x > 0 ? 1 : -1, axis_, clock_.elapsed())) {
            heldButton_.clear();
            x_ = y_ = 0;
            return;
        }
        refresh();
    }
    emit inputRequested(x, y);
}

void SeatPanel::setAxisDisplays(const QJsonObject &displays) {
    QJsonObject validated;
    QSet<int> allowed;
    for (auto it = displays.begin(); it != displays.end(); ++it) {
        bool ok = false;
        const int code = it.key().toInt(&ok);
        const auto v = it.value();
        if (!ok || code < 32 || code > 47 || it.key() != QString::number(code) || !v.isDouble() ||
            v.toDouble() != v.toInt(-1) || v.toInt(-1) < 0 || v.toInt(-1) > 63)
            continue;
        if (v.toInt() > 0) {
            validated.insert(it.key(), v);
            allowed.insert(int(seatAxisFromCode(code)));
        }
    }
    QJsonObject available;
    for (auto it = validated.begin(); it != validated.end(); ++it)
        available.insert(it.key(), true);
    if (validated == displays_ && available == available_)
        return;
    displays_ = validated;
    picture_ = -1;
    available_ = {};
    for (auto it = displays_.begin(); it != displays_.end(); ++it)
        available_.insert(it.key(), true);
    navigation_.setAllowedAxes(allowed);
    cancelInput();
}

void SeatPanel::setAvailableAxes(const QJsonObject &available) {
    QJsonObject validated;
    QSet<int> allowed;
    for (auto it = available.begin(); it != available.end(); ++it) {
        bool ok = false;
        const int code = it.key().toInt(&ok);
        if (ok && code >= 32 && code <= 47 && it.key() == QString::number(code) &&
            it.value().isBool() && it.value().toBool()) {
            validated.insert(it.key(), true);
            allowed.insert(int(seatAxisFromCode(code)));
        }
    }
    if (validated == available_ && displays_.isEmpty())
        return;
    available_ = validated;
    displays_ = {};
    picture_ = 0;
    navigation_.setAllowedAxes(allowed);
    cancelInput();
}

void SeatPanel::cancelInput() {
    if (cursorButton_)
        cursorButton_->setDown(false);
    cursorButton_.clear();
    cursorKeys_.clear();
    cursorActions_.clear();
    cursorBlocked_ = false;
    navigation_.cancel();
    heldButton_.clear();
    x_ = y_ = 0;
    refresh();
    emit inputRequested(0, 0);
}

void SeatPanel::setCursorHotkeys(const QList<QKeySequence> &keys, bool enabled) {
    if (keys.size() != 4)
        return;
    if (keys == cursorHotkeys_ && enabled == hotkeysEnabled_)
        return;
    cancelInput();
    cursorHotkeys_ = keys;
    hotkeysEnabled_ = enabled;
    refresh();
}

void SeatPanel::setInputActive(bool active) {
    if (active_ == active)
        return;
    active_ = active;
    cancelInput();
}

void SeatPanel::setSelection(SeatAxis axis, quint64 revision, const QString &configuredName,
                             int picture) {
    const bool renamed = configuredName_ != configuredName;
    configuredName_ = configuredName;
    const bool repainted = picture_ != picture;
    picture_ = picture >= 0 && picture <= 63 ? picture : -1;
    const bool wasFailed = navigation_.failed();
    if (revision != revision_ && axis != SeatAxis::Unknown) {
        revision_ = revision;
        navigation_.confirm(axis, clock_.elapsed());
        if (navigation_.failed() && heldButton_ && y_ == 0) {
            heldButton_.clear();
            x_ = 0;
            emit inputRequested(0, 0);
        }
    }
    if (axis_ == axis && !renamed && !repainted && wasFailed == navigation_.failed())
        return;
    axis_ = axis;
    if (y_ != 0)
        cancelInput();
    refresh();
}

void SeatPanel::refresh() {
    const bool configured = available_.value(QString::number(seatAxisCode(axis_))).toBool();
    const int mask = axis_ == SeatAxis::Unknown ? 0 : picture();
    if (!available_.value(QString::number(seatAxisCode(displayAxis_))).toBool()) {
        displayAxis_ = SeatAxis::Unknown;
        displayPicture_ = 0;
        displayName_.clear();
    }
    if (axis_ != SeatAxis::Unknown && !configured && !navigation_.busy()) {
        displayAxis_ = SeatAxis::Unknown;
        displayPicture_ = 0;
        displayName_.clear();
    }
    if (axis_ != SeatAxis::Unknown && configured) {
        displayAxis_ = axis_;
        displayPicture_ = mask;
        displayName_ = configuredName_.isEmpty() ? text(seatAxisName(axis_)) : configuredName_;
        if (configuredName_.isEmpty() && axis_ >= SeatAxis::Function5)
            displayName_ = displayName_.arg(seatAxisCode(axis_) - 0x20 + 1);
    }
    ui_->seatView->setDisplay(displayPicture_, displayAxis_);
    auto name =
        displayAxis_ == SeatAxis::Unknown ? text("Waiting for seat selection") : displayName_;
    if (navigation_.failed())
        name += "\n" + text("Seat selection not confirmed");
    ui_->seatNameLabel->setText(name);
    ui_->seatView->setToolTip(navigation_.busy() || axis_ == SeatAxis::Unknown
                                  ? text("Waiting for seat selection")
                                  : (axis_ != SeatAxis::Unknown && mask == 0
                                         ? text("No seat graphic assigned")
                                         : QString()));
    ui_->seatPreviousButton->setText(text("Previous"));
    ui_->seatNextButton->setText(text("Next"));
    ui_->seatUpButton->setText(text("Up"));
    ui_->seatDownButton->setText(text("Down"));
    const QList<HotkeyButton *> buttons{ui_->seatPreviousButton, ui_->seatNextButton,
                                        ui_->seatUpButton, ui_->seatDownButton};
    const QStringList names{text("Previous"), text("Next"), text("Up"), text("Down")};
    for (int i = 0; i < 4; ++i) {
        const auto hint = hotkeysEnabled_ ? hotkeyHint(cursorHotkeys_[i]) : QString();
        buttons[i]->setHotkeyHint(hint);
        buttons[i]->setToolTip(names[i] + (hint.isEmpty() ? QString() : " (" + hint + ")"));
    }
    const bool moving = mask > 0 &&
                        available_.value(QString::number(seatAxisCode(axis_))).toBool() &&
                        !navigation_.busy();
    ui_->seatUpButton->setEnabled(moving);
    ui_->seatDownButton->setEnabled(moving);
    ui_->seatPreviousButton->setEnabled(!available_.isEmpty() && !navigation_.busy());
    ui_->seatNextButton->setEnabled(!available_.isEmpty() && !navigation_.busy());
}

void SeatPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange && !isEnabled())
        cancelInput();
    if (event->type() == QEvent::LanguageChange)
        refresh();
}

bool SeatPanel::eventFilter(QObject *target, QEvent *event) {
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease)
        return QWidget::eventFilter(target, event);
    auto *key = static_cast<QKeyEvent *>(event);
    if (!hotkeysEnabled_)
        return QWidget::eventFilter(target, event);
    const auto combo = QKeyCombination(key->modifiers() & ~Qt::KeypadModifier, Qt::Key(key->key()));
    const int action = cursorActions_.contains(key->key())
                           ? cursorActions_.value(key->key())
                           : cursorHotkeys_.indexOf(QKeySequence(combo));
    if (action < 0 || (!cursorActions_.contains(key->key()) && QKeySequence(combo).isEmpty()))
        return QWidget::eventFilter(target, event);
    QPushButton *button = QList<QPushButton *>{ui_->seatPreviousButton, ui_->seatNextButton,
                                               ui_->seatUpButton, ui_->seatDownButton}[action];
    const double x = action == 0   ? -100
                     : action == 1 ? 100
                                   : 0,
                 y = action == 2   ? 100
                     : action == 3 ? -100
                                   : 0;
    if (event->type() == QEvent::KeyRelease && cursorKeys_.contains(key->key())) {
        if (key->isAutoRepeat()) {
            event->accept();
            return true;
        }
        cursorKeys_.remove(key->key());
        cursorActions_.remove(key->key());
        if (cursorButton_ == button) {
            button->setDown(false);
            cursorButton_.clear();
            if (y != 0 && !cursorBlocked_)
                cancelInput();
        }
        if (cursorKeys_.isEmpty())
            cursorBlocked_ = false;
        event->accept();
        return true;
    }
    auto *widget = qobject_cast<QWidget *>(target);
    if (event->type() != QEvent::KeyPress || !active_ || !isEnabled() || !isVisible() || !widget ||
        widget->window() != window())
        return QWidget::eventFilter(target, event);
    // Connection fields and editable controls keep their normal cursor keys.
    for (auto *parent = widget; parent && parent != window(); parent = parent->parentWidget())
        if (parent->inherits("QLineEdit") || parent->inherits("QComboBox") ||
            parent->inherits("QAbstractSpinBox") || parent->inherits("QTextEdit") ||
            parent->inherits("QPlainTextEdit"))
            return QWidget::eventFilter(target, event);
    event->accept();
    if (key->isAutoRepeat() || cursorKeys_.contains(key->key()))
        return true;
    cursorKeys_.insert(key->key());
    cursorActions_.insert(key->key(), action);
    if (cursorKeys_.size() > 1) {
        const auto keys = cursorKeys_;
        const auto actions = cursorActions_;
        cancelInput();
        cursorKeys_ = keys;
        cursorActions_ = actions;
        cursorBlocked_ = true;
        return true;
    }
    if (cursorBlocked_ || !button->isEnabled())
        return true;
    cursorButton_ = button;
    button->setDown(true);
    begin(button, x, y);
    return true;
}
} // namespace attendant

namespace attendant {
int SeatPanel::picture() const {
    return picture_ >= 0 ? picture_ : displays_.value(QString::number(seatAxisCode(axis_))).toInt();
}
} // namespace attendant
