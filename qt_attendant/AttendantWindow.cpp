/**
 * @file AttendantWindow.cpp
 * @brief Bgm window presenting input, configuration and confirmed controller state.
 */
#include "AttendantWindow.h"
#include "AttendantController.h"
#include "HotkeyLabel.h"
#include "SeatModel3D.h"
#include "SeatScene3D.h"
#include "SeatView.h"
#include "hotkey_hint.h"
#include "ui_attendant_window.h"
#include "ui_preferences_dialog.h"
#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QKeyEvent>
#include <QKeySequenceEdit>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QPainter>
#include <QScopedValueRollback>
#include <QScrollArea>
#include <QSet>
#include <QSettings>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <Qt3DRender/QRenderCapture>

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
 * @brief Action names shared by this implementation.
 */
const char *const actionNames[] = {QT_TRANSLATE_NOOP("RNet", "Softkey 1"),
                                   QT_TRANSLATE_NOOP("RNet", "Softkey 2"),
                                   QT_TRANSLATE_NOOP("RNet", "Softkey 3"),
                                   QT_TRANSLATE_NOOP("RNet", "Softkey 4"),
                                   QT_TRANSLATE_NOOP("RNet", "Next mode"),
                                   QT_TRANSLATE_NOOP("RNet", "Take / return control"),
                                   QT_TRANSLATE_NOOP("RNet", "Speed up"),
                                   QT_TRANSLATE_NOOP("RNet", "Speed down"),
                                   QT_TRANSLATE_NOOP("RNet", "Pause / resume control"),
                                   QT_TRANSLATE_NOOP("RNet", "Neutral input"),
                                   QT_TRANSLATE_NOOP("RNet", "Open menu"),
                                   QT_TRANSLATE_NOOP("RNet", "Previous seat function"),
                                   QT_TRANSLATE_NOOP("RNet", "Next seat function"),
                                   QT_TRANSLATE_NOOP("RNet", "Seat up (hold)"),
                                   QT_TRANSLATE_NOOP("RNet", "Seat down (hold)"),
                                   QT_TRANSLATE_NOOP("RNet", "Cycle speed")};

/**
 * @brief Returns the default hotkeys value.
 * @return The default hotkeys result.
 */
QList<QKeySequence> defaultHotkeys() {
    QList<QKeySequence> result;
    for (const auto *key : {"F1", "F2", "F3", "F4", "M", "F8", "+", "-", "F9", "Esc", ",", "Left",
                            "Right", "Up", "Down", "S"})
        result.append(QKeySequence::fromString(key, QKeySequence::PortableText));
    return result;
}

/**
 * @brief Validates hotkeys.
 * @param keys Keys supplied by the caller.
 * @return The validate hotkeys result.
 */
QString validateHotkeys(const QList<QKeySequence> &keys) {
    QSet<int> used;
    for (int i = 0; i < keys.size(); ++i) {
        if (keys[i].isEmpty())
            continue;
        const auto combo = keys[i][0];
        const auto key = combo.key();
        // Normal widget/dialog navigation must remain available.
        if (keys[i].count() != 1 || key == Qt::Key_unknown || key == Qt::Key_Tab ||
            key == Qt::Key_Backtab || key == Qt::Key_Return || key == Qt::Key_Enter ||
            key == Qt::Key_Space ||
            (key == Qt::Key_F4 && combo.keyboardModifiers() == Qt::AltModifier) ||
            (key == Qt::Key_Escape && i != 9))
            return text("This key is reserved for dialog or window navigation.");
        if (used.contains(combo.toCombined()))
            return text("Each hotkey must be unique.");
        used.insert(combo.toCombined());
    }
    return {};
}

/**
 * @brief Returns the function name value.
 * @param code Protocol code or raw value.
 * @param labels Labels supplied by the caller.
 * @return The function name result.
 */
QString functionName(int code, const QJsonObject &labels) {
    switch (code) {
    case 255:
        return text("Not assigned");
    case 59:
        return text("Lights");
    case 60:
        return text("Left indicator");
    case 61:
        return text("Right indicator");
    case 62:
        return text("Hazards");
    case 64:
        return text("Settings");
    case 11:
        return text("Next mode");
    case 12:
        return text("Previous mode");
    case 21:
        return text("Speed up");
    case 22:
        return text("Speed down");
    default:
        if (code >= 13 && code <= 20)
            return text("Mode %1").arg(code - 12);
        return labels.value(QString::number(code)).toString(text("Function %1").arg(code));
    }
}
} // namespace

AttendantWindow::AttendantWindow(AttendantController *controller, QWidget *parent)
    : QWidget(parent), ui_(std::make_unique<Ui::AttendantWindow>()), controller_(controller) {
    ui_->setupUi(this);
    for (auto *label : {ui_->profileDisplayLabel, ui_->modeDisplayLabel}) {
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        label->setMinimumHeight(26);
    }
    ui_->joystickPad->setDarkTheme(true);
    ui_->seatPanel->loadReferenceArtwork();
    ui_->seatPanel->setStyleSheet("QLabel#seatNameLabel { color: #f5faff; font-weight: bold; } "
                                  "QPushButton { font-size: 12px; padding: 5px; }");
    connect(controller_, &AttendantController::changed, this, &AttendantWindow::refresh);
    connect(controller_, &AttendantController::closeReady, this, &QWidget::close);
    connect(ui_->joystickPad, &JoystickView::inputRequested, this, [this](double x, double y) {
        if (controller_->modeNumber() == 1)
            controller_->setAxes(x, y);
    });
    connect(ui_->seatPanel, &SeatPanel::inputRequested, this, [this](double x, double y) {
        if (controller_->modeNumber() == 2)
            controller_->setAxes(x, y);
    });
    connect(ui_->takeControlButton, &QPushButton::clicked, controller_, [this] {
        if (controller_->remoteInputActive())
            controller_->endRemoteInput();
        else
            controller_->toggleDrivingControl();
    });
    connect(ui_->profileButton, &QPushButton::clicked, controller_,
            &AttendantController::nextProfile);
    connect(ui_->speedButton, &QPushButton::clicked, controller_, &AttendantController::nextSpeed);
    connect(ui_->speedDownButton, &QPushButton::clicked, this,
            [this] { controller_->stepSpeed(-1); });
    connect(ui_->speedUpButton, &QPushButton::clicked, this, [this] { controller_->stepSpeed(1); });
    for (auto *key : {ui_->softkey1, ui_->softkey2, ui_->softkey3, ui_->softkey4})
        connect(key, &CjsmSoftkey::functionRequested, this, &AttendantWindow::requestSoftkey);
    noticeTimer_.setSingleShot(true);
    connect(&noticeTimer_, &QTimer::timeout, this, [this] {
        softkeyNotice_.clear();
        refresh();
    });
    connect(ui_->menuButton, &QPushButton::clicked, this, &AttendantWindow::showSoftkeySettings);
    geometryTimer_.setSingleShot(true);
    geometryTimer_.setInterval(250);
    connect(&geometryTimer_, &QTimer::timeout, this, &AttendantWindow::saveWindowGeometry);
    loadPreferences();
    applyLayoutPreferences();
    refresh();
    const auto saved = QSettings().value("bgm/windowGeometry").toByteArray();
    if (!saved.isEmpty())
        restoreGeometry(saved);
    geometryReady_ = true;
    qApp->installEventFilter(this);
    if (SeatScene3D::guiEnabled()) {
        ui_->seatPanel->findChild<SeatView *>()->useSharedScene();
        guiScene_ = new SeatScene3D(this);
        guiScene_->setObjectName("completeGuiScene3D");
        guiScene_->setAttribute(Qt::WA_TransparentForMouseEvents);
        guiScene_->setGeometry(rect());
        guiScene_->show();
        guiScene_->raise();
        guiRenderTimer_.setInterval(33);
        connect(&guiRenderTimer_, &QTimer::timeout, this, &AttendantWindow::renderGuiScene);
        guiRenderTimer_.start();
    }
}

void AttendantWindow::renderGuiScene() {
    if (!guiScene_ || !isVisible() || isMinimized())
        return;
    guiScene_->setGeometry(rect());
    guiScene_->raise();
    QImage image(size() * devicePixelRatioF(), QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(devicePixelRatioF());
    image.fill(Qt::transparent);
    QPainter painter(&image);
    render(&painter, QPoint(), QRegion(), QWidget::DrawWindowBackground);
    // Keep the original widgets in place for native input, focus, accessibility
    // and hold/release handling. Only their rendering goes through Qt 3D.
    for (auto *child : findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
        if (child != guiScene_ && !child->isWindow() && child->isVisible())
            child->render(&painter, child->pos(), QRegion(),
                          QWidget::DrawWindowBackground | QWidget::DrawChildren);
    }
    auto *seat = ui_->seatPanel->findChild<SeatView *>();
    QRect seatRect;
    if (seat->isVisible()) {
        seatRect = QRect(seat->mapTo(this, QPoint()), seat->size());
        painter.setCompositionMode(QPainter::CompositionMode_Clear);
        painter.fillRect(seatRect, Qt::transparent);
    }
    painter.end();
    guiScene_->setDisplay(seat->displayMask(), seat->displayAxis());
    guiScene_->setGuiSurface(image, seatRect);
}

void AttendantWindow::captureScreenshot(const QString &path) {
    if (!guiScene_) {
        emit screenshotSaved(grab().save(path));
        return;
    }
    renderGuiScene();
    auto *reply = guiScene_->requestCapture();
    connect(reply, &Qt3DRender::QRenderCaptureReply::completed, this, [this, reply, path] {
        emit screenshotSaved(!reply->image().isNull() && reply->saveImage(path));
        reply->deleteLater();
    });
}

AttendantWindow::~AttendantWindow() {
    saveWindowGeometry();
    qApp->removeEventFilter(this);
}

void AttendantWindow::loadPreferences() {
    QSettings settings;
    settings.beginGroup("bgm/ui");
    compact_ = settings.value("compact", true).toBool();
    showSoftkeys_ = settings.value("softkeys", true).toBool();
    diagnostics_ = settings.value("diagnostics", false).toBool();
    hotkeysEnabled_ = settings.value("hotkeysEnabled", true).toBool();
    for (unsigned code = 0x2c; code <= 0x2f; ++code) {
        const auto label =
            settings.value(QString("seatLabels/%1").arg(code)).toString().trimmed().left(96);
        if (!label.isEmpty())
            seatLabels_.insert(code, label);
    }
    hotkeys_ = defaultHotkeys();
    const auto saved = settings.value("hotkeys").toStringList();
    if (saved.size() == hotkeys_.size() || saved.size() == 11) {
        QList<QKeySequence> loaded;
        for (const auto &key : saved)
            loaded.append(QKeySequence::fromString(key, QKeySequence::PortableText));
        if (loaded.size() == 11) {
            if (loaded[4] == QKeySequence("F6") && !loaded.contains(QKeySequence("M")))
                loaded[4] = QKeySequence("M");
            auto added = defaultHotkeys().mid(11);
            for (auto &key : added)
                if (loaded.contains(key))
                    key = QKeySequence();
            loaded += added;
        }
        // Move only former defaults to plain keys; preserve custom chords.
        for (const auto &entry :
             QList<QPair<int, QString>>{{4, "Ctrl+M"}, {10, "Ctrl+,"}, {15, "Ctrl+S"}}) {
            const auto plain = QKeySequence(entry.second.mid(5));
            if (loaded[entry.first] == QKeySequence(entry.second) && !loaded.contains(plain))
                loaded[entry.first] = plain;
        }
        if (validateHotkeys(loaded).isEmpty())
            hotkeys_ = loaded;
    }
}

void AttendantWindow::savePreferences() {
    QSettings settings;
    settings.beginGroup("bgm/ui");
    settings.setValue("compact", compact_);
    settings.setValue("softkeys", showSoftkeys_);
    settings.setValue("diagnostics", diagnostics_);
    settings.setValue("hotkeysEnabled", hotkeysEnabled_);
    QStringList keys;
    for (const auto &key : hotkeys_)
        keys.append(key.toString(QKeySequence::PortableText));
    settings.setValue("hotkeys", keys);
    for (unsigned code = 0x2c; code <= 0x2f; ++code)
        settings.setValue(QString("seatLabels/%1").arg(code), seatLabels_.value(code));
}

void AttendantWindow::saveWindowGeometry() {
    if (geometryReady_ && !isMinimized())
        QSettings().setValue("bgm/windowGeometry", saveGeometry());
}

void AttendantWindow::applyLayoutPreferences() {
    ui_->mainLayout->setContentsMargins(compact_ ? 10 : 16, compact_ ? 10 : 16, compact_ ? 10 : 16,
                                        compact_ ? 10 : 16);
    ui_->mainLayout->setSpacing(compact_ ? 6 : 10);
    for (auto *key : {ui_->softkey1, ui_->softkey2, ui_->softkey3, ui_->softkey4}) {
        key->setMinimumSize(compact_ ? QSize(54, 54) : QSize(64, 70));
        key->setMaximumSize(compact_ ? 66 : 74, QWIDGETSIZE_MAX);
        key->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        key->setVisible(showSoftkeys_);
    }
    ui_->leftKeysLayout->setSpacing(6);
    ui_->rightKeysLayout->setSpacing(6);
    for (auto *side : {ui_->leftKeysLayout, ui_->rightKeysLayout}) {
        side->setStretch(0, 1);
        side->setStretch(1, 1);
    }
    ui_->joystickPad->setMinimumSize(compact_ ? QSize(140, 140) : QSize(180, 180));
    ui_->seatPanel->findChild<SeatView *>()->setMinimumSize(compact_ ? QSize(140, 140)
                                                                     : QSize(170, 180));
    for (auto *button : ui_->seatPanel->findChildren<QPushButton *>())
        button->setMinimumSize(compact_ ? QSize(62, 32) : QSize(72, 34));
    ui_->axesLabel->setVisible(diagnostics_);
    ui_->sentLabel->setVisible(diagnostics_);
    ui_->seatPanel->setCursorHotkeys(hotkeys_.mid(11, 4), hotkeysEnabled_);
    ui_->joystickPad->setCursorHotkeys(hotkeys_.mid(11, 4), hotkeysEnabled_);
    ui_->menuButton->setText(text("Menu"));
    ui_->menuButton->setToolTip(text("BGM settings"));
}

void AttendantWindow::cancelLocalInput() {
    heldHotkeys_.clear();
    for (auto *key : {ui_->softkey1, ui_->softkey2, ui_->softkey3, ui_->softkey4})
        key->cancelGesture();
    ui_->joystickPad->setInputActive(false);
    ui_->seatPanel->setInputActive(false);
    controller_->setAxes(0, 0);
    ui_->joystickPad->setInputActive(inputActive_ && controller_->modeNumber() == 1);
    ui_->seatPanel->setInputActive(inputActive_ && controller_->modeNumber() == 2);
}

void AttendantWindow::triggerHotkey(int action) {
    switch (action) {
    case 4:
        if (ui_->profileButton->isEnabled()) {
            cancelLocalInput();
            controller_->nextProfile();
        }
        break;
    case 5:
        if (ui_->takeControlButton->isEnabled()) {
            cancelLocalInput();
            ui_->takeControlButton->click();
        }
        break;
    case 6:
        if (ui_->speedUpButton->isEnabled())
            ui_->speedUpButton->click();
        break;
    case 7:
        if (ui_->speedDownButton->isEnabled())
            ui_->speedDownButton->click();
        break;
    case 8:
        cancelLocalInput();
        controller_->setControlSuspended(!controller_->controlSuspended());
        break;
    case 9:
        cancelLocalInput();
        break;
    case 10:
        showSoftkeySettings();
        break;
    case 15:
        if (ui_->speedButton->isEnabled())
            ui_->speedButton->click();
        break;
    }
}

void AttendantWindow::setBleStatus(const QString &status, bool error) {
    ui_->bleStatusLabel->setText(status);
    ui_->bleStatusLabel->setVisible(!status.isEmpty());
    ui_->bleStatusLabel->setStyleSheet(error ? "color: #a72c28; font-weight: bold;"
                                             : "color: #526b87;");
    refresh();
}

void AttendantWindow::refresh() {
    if (refreshing_)
        return;
    const QScopedValueRollback guard(refreshing_, true);
    setWindowTitle(text("R-Net Control"));
    ui_->titleLabel->setText(windowTitle());
    ui_->batteryGauge->setPercent(controller_->batteryPercent());
    ui_->canLabel->setText(controller_->canInterface() +
                           (diagnostics_ ? " · " + controller_->canCount() : QString()));
    ui_->controlStatus->setText(controller_->statusText());
    const QString statusStyle = controller_->attendantControl()
                                    ? "color: #13744b; font-weight: bold;"
                                    : "color: #526b87; font-weight: bold;";
    if (ui_->controlStatus->styleSheet() != statusStyle)
        ui_->controlStatus->setStyleSheet(statusStyle);
    ui_->takeControlButton->setEnabled(controller_->controlsEnabled() ||
                                       controller_->remoteInputActive());
    ui_->takeControlButton->setText(
        text(controller_->attendantControl() || controller_->remoteInputActive() ? "Return control"
                                                                                 : "Take control"));
    const bool functions = controller_->controlsEnabled() && !controller_->remoteInputActive() &&
                           (!controller_->canTxAllowed() || controller_->attendantControl());
    ui_->profileButton->setEnabled(functions);
    ui_->speedButton->setEnabled(functions);
    const auto profileName = controller_->configuredProfileName().isEmpty()
                                 ? text("Profile %1").arg(controller_->profile())
                                 : controller_->configuredProfileName();
    const auto modeName = controller_->configuredModeName().isEmpty()
                              ? text("Mode %1").arg(controller_->modeNumber())
                              : controller_->configuredModeName();
    ui_->profileButton->setText("MODE");
    const int nameWidth = qMax(80, ui_->controlFrame->contentsRect().width() - 32);
    ui_->profileDisplayLabel->setText(
        ui_->profileDisplayLabel->fontMetrics().elidedText(profileName, Qt::ElideRight, nameWidth));
    ui_->modeDisplayLabel->setText(
        ui_->modeDisplayLabel->fontMetrics().elidedText(modeName, Qt::ElideRight, nameWidth));
    ui_->profileDisplayLabel->setToolTip("<qt>" + profileName.toHtmlEscaped() + "</qt>");
    ui_->modeDisplayLabel->setToolTip("<qt>" + modeName.toHtmlEscaped() + "</qt>");
    const auto tooltip = profileName + " (" + text("Profile %1").arg(controller_->profile()) +
                         ")\n" + modeName + " (" + text("Mode %1").arg(controller_->modeNumber()) +
                         ")";
    ui_->profileButton->setToolTip("<qt>" + tooltip.toHtmlEscaped().replace("\n", "<br>") +
                                   "</qt>");
    ui_->speedButton->setText(text("Speed %1%").arg(controller_->inputLimit()));
    ui_->speedDownButton->setEnabled(functions && controller_->inputLimit() > 0);
    ui_->speedUpButton->setEnabled(functions && controller_->inputLimit() < 100);
    ui_->speedDownButton->setAccessibleName(text("Speed down"));
    ui_->speedUpButton->setAccessibleName(text("Speed up"));
    const auto softkeys = controller_->softkeyConfiguration();
    const auto bindings = softkeys.value("modes")
                              .toObject()
                              .value(QString::number(controller_->modeNumber() - 1))
                              .toArray();
    const auto labels = softkeys.value("function_names").toObject();
    const auto disabled = softkeys.value("disabled").toArray();
    const int hold = softkeys.value("hold_ms").toInt(1000);
    const QList<CjsmSoftkey *> buttons{ui_->softkey1, ui_->softkey2, ui_->softkey3, ui_->softkey4};
    if (softkeyMode_ != controller_->modeNumber()) {
        for (auto *key : buttons)
            key->cancelGesture();
        softkeyMode_ = controller_->modeNumber();
    }
    for (int i = 0; i < 4; ++i) {
        const auto binding = bindings.size() == 4 ? bindings[i].toObject() : QJsonObject();
        const int first = binding.value("short").toInt(255),
                  second = binding.value("long").toInt(255);
        const auto firstName = functionName(first, labels),
                   secondName = functionName(second, labels);
        auto *key = buttons[i];
        key->configure(first, second, hold, firstName, secondName, i >= 2);
        const auto supported = [](int code) {
            return code == 64 || AttendantController::supportsButtonFunction(code);
        };
        key->setEnabled(functions && !(disabled.size() == 4 && disabled[i].toBool()) &&
                        (supported(first) || supported(second)));
        auto tooltip = text("Short press: %1\nHold %2 s: %3")
                           .arg(firstName, QString::number(hold / 1000.0, 'f', 1), secondName);
        if ((first != 255 && !supported(first)) || (second != 255 && !supported(second)))
            tooltip += "\n" + text("This binding includes a function not supported by the BGM.");
        if (hotkeysEnabled_ && !hotkeys_[i].isEmpty())
            tooltip += "\n" + text("Hotkey: %1").arg(hotkeyHint(hotkeys_[i]));
        key->setHotkeyHint(hotkeysEnabled_ ? hotkeyHint(hotkeys_[i]) : QString());
        key->setToolTip(tooltip);
    }
    const QList<HotkeyButton *> hintButtons{ui_->profileButton, ui_->takeControlButton,
                                            ui_->speedUpButton, ui_->speedDownButton,
                                            ui_->menuButton,    ui_->speedButton};
    const QList<int> hintActions{4, 5, 6, 7, 10, 15};
    for (int i = 0; i < hintButtons.size(); ++i)
        hintButtons[i]->setHotkeyHint(hotkeysEnabled_ ? hotkeyHint(hotkeys_[hintActions[i]])
                                                      : QString());
    const bool seating = controller_->modeNumber() == 2;
    const bool canMove = controller_->controlsEnabled() && controller_->attendantControl() &&
                         !controller_->remoteInputActive();
    ui_->modeStack->setCurrentIndex(seating ? 1 : 0);
    ui_->joystickPad->setEnabled(canMove && !seating);
    if (controller_->usesIcsSeating())
        ui_->seatPanel->setAvailableAxes(controller_->seatAvailabilityMap());
    else
        ui_->seatPanel->setAxisDisplays(controller_->seatDisplayMap());
    auto axisName = controller_->configuredAxisName();
    const unsigned axisCode = seatAxisCode(controller_->seatAxis());
    if (controller_->usesIcsSeating() && !seatLabels_.value(axisCode).isEmpty())
        axisName = seatLabels_.value(axisCode);
    if (axisName.isEmpty() && controller_->usesIcsSeating() && axisCode >= 0x2c && axisCode <= 0x2f)
        axisName = text("Option %1").arg(axisCode - 0x2b);
    ui_->seatPanel->setSelection(
        controller_->seatAxis(), controller_->seatSelectionRevision(), axisName,
        controller_->usesIcsSeating() ? int(controller_->seatPictureMask()) : -1);
    ui_->seatPanel->setEnabled(canMove && seating);
    ui_->joystickPad->setInputActive(inputActive_ && !seating);
    ui_->seatPanel->setInputActive(inputActive_ && seating);
    ui_->joystickPad->setDisplayAxes(controller_->inputX(), controller_->inputY());
    ui_->axesLabel->setText(
        QString("X %1   Y %2").arg(controller_->outputX()).arg(controller_->outputY()));
    ui_->sentLabel->setText(controller_->canTxAllowed()
                                ? text("Sent: %1").arg(controller_->canTxCount())
                                : text("Simulation"));
    const auto detail = controller_->remoteInputActive()
                            ? text("BLE remote control active; local return remains available")
                            : controller_->detail();
    ui_->detailLabel->setText(softkeyNotice_.isEmpty() ? detail : softkeyNotice_);
    ui_->detailLabel->setVisible(!detail.isEmpty() || !softkeyNotice_.isEmpty());
    // QStackedWidget reserves the larger page even while it is hidden, so
    // driving and seating share one resizable geometry and minimum size.
    const auto required =
        layout()->minimumSize().expandedTo(compact_ ? QSize(420, 450) : QSize(560, 570));
    if (minimumSize() != required)
        setMinimumSize(required);
}

void AttendantWindow::requestSoftkey(int code) {
    if (!inputActive_ || !controller_->controlsEnabled() || controller_->remoteInputActive())
        return;
    if (code == 64) {
        showSoftkeySettings();
        return;
    }
    if (!controller_->invokeButtonFunction(code)) {
        softkeyNotice_ = text("This function is not supported by the BGM.");
        noticeTimer_.start(4000);
        refresh();
    }
}

void AttendantWindow::showSoftkeySettings() {
    cancelLocalInput();
    if (auto *existing = findChild<QDialog *>("softkeySettings")) {
        existing->raise();
        existing->activateWindow();
        return;
    }
    auto *dialog = new QDialog(this);
    dialog->setObjectName("softkeySettings");
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    auto form = std::make_shared<Ui::AttendantPreferences>();
    form->setupUi(dialog);
    dialog->setWindowTitle(text("BGM settings"));
    dialog->setWindowModality(Qt::WindowModal);
    form->buttons->button(QDialogButtonBox::Save)->setText(text("Save"));
    form->buttons->button(QDialogButtonBox::Cancel)->setText(text("Cancel"));
    form->buttons->button(QDialogButtonBox::RestoreDefaults)->setText(text("Restore defaults"));
    form->description->setText(text("Local BGM preferences. Controller configuration remains the "
                                    "source of the softkey functions."));
    form->tabs->setTabText(0, text("Display"));
    form->tabs->setTabText(1, text("Hotkeys"));
    form->tabs->setTabText(2, text("Softkeys"));
    form->tabs->setTabText(3, text("Seat labels"));
    form->seatLabelsHint->setText(
        text("Local display labels for options 1–4. Empty fields use the controller name or Option "
             "X. Labels do not change the selected function."));
    QList<QLineEdit *> seatEditors;
    for (unsigned code = 0x2c; code <= 0x2f; ++code) {
        auto *edit = new QLineEdit(seatLabels_.value(code), dialog);
        edit->setMaxLength(96);
        edit->setObjectName(QString("seatLabel%1").arg(code));
        edit->setPlaceholderText(text("Controller name / Option %1").arg(code - 0x2b));
        form->seatLabelsForm->addRow(text("Option %1").arg(code - 0x2b), edit);
        seatEditors.append(edit);
    }
    form->compactCheck->setText(text("Compact layout"));
    form->compactCheck->setChecked(compact_);
    form->softkeysCheck->setText(text("Show side softkeys"));
    form->softkeysCheck->setChecked(showSoftkeys_);
    form->diagnosticsCheck->setText(text("Show CAN and joystick counters"));
    form->diagnosticsCheck->setChecked(diagnostics_);
    form->geometryHint->setText(text(
        "Window position and size are saved automatically, including when hidden in the tray."));
    form->hotkeysCheck->setText(text("Enable hotkeys in the active BGM window"));
    form->hotkeysCheck->setChecked(hotkeysEnabled_);
    form->keysHint->setText(
        text("All BGM actions are listed. Softkeys support short press and hold; seat up/down act "
             "while held. Empty entries disable a hotkey. Tab / Shift+Tab: focus; Space / Enter: "
             "focused button; Alt+F4: close to tray; Esc in dialogs: cancel."));
    QList<QKeySequenceEdit *> editors;
    for (int i = 0; i < hotkeys_.size(); ++i) {
        auto *edit = new QKeySequenceEdit(hotkeys_[i], dialog);
        edit->setObjectName(QString("hotkey%1").arg(i));
        edit->setMaximumSequenceLength(1);
        edit->setClearButtonEnabled(true);
        editors.append(edit);
        form->hotkeyForm->addRow(text(actionNames[i]), edit);
    }
    form->bindingsHint->setText(text("Current mode: %1. Short function above; hold function below. "
                                     "Assignments are read from the controller.")
                                    .arg(controller_->configuredModeName().isEmpty()
                                             ? text("Mode %1").arg(controller_->modeNumber())
                                             : controller_->configuredModeName()));
    auto *table = form->bindingsTable;
    table->setRowCount(4);
    table->setColumnCount(3);
    table->setHorizontalHeaderLabels({text("Softkey"), text("Short press"), text("Hold")});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->verticalHeader()->hide();
    const auto config = controller_->softkeyConfiguration();
    const auto keys = config.value("modes")
                          .toObject()
                          .value(QString::number(controller_->modeNumber() - 1))
                          .toArray();
    for (int i = 0; i < 4; ++i) {
        const auto binding = keys.size() == 4 ? keys[i].toObject() : QJsonObject();
        table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
        for (int j = 0; j < 2; ++j)
            table->setItem(i, j + 1,
                           new QTableWidgetItem(
                               functionName(binding.value(j == 0 ? "short" : "long").toInt(255),
                                            config.value("function_names").toObject())));
    }
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    auto validate = [form, editors] {
        QList<QKeySequence> keys;
        for (auto *edit : editors)
            keys.append(edit->keySequence());
        const auto error = validateHotkeys(keys);
        form->validationLabel->setText(error);
        form->buttons->button(QDialogButtonBox::Save)->setEnabled(error.isEmpty());
        return keys;
    };
    for (auto *edit : editors)
        connect(edit, &QKeySequenceEdit::keySequenceChanged, dialog, [validate] { validate(); });
    connect(form->hotkeysCheck, &QCheckBox::toggled, form->hotkeysScroll, &QWidget::setEnabled);
    form->hotkeysScroll->setEnabled(hotkeysEnabled_);
    connect(form->buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, dialog,
            [form, editors, seatEditors] {
                for (auto *edit : seatEditors)
                    edit->clear();
                form->compactCheck->setChecked(true);
                form->softkeysCheck->setChecked(true);
                form->diagnosticsCheck->setChecked(false);
                form->hotkeysCheck->setChecked(true);
                const auto defaults = defaultHotkeys();
                for (int i = 0; i < editors.size(); ++i)
                    editors[i]->setKeySequence(defaults[i]);
            });
    connect(form->buttons, &QDialogButtonBox::accepted, dialog,
            [this, dialog, form, validate, seatEditors] {
                const auto keys = validate();
                if (!validateHotkeys(keys).isEmpty())
                    return;
                cancelLocalInput();
                compact_ = form->compactCheck->isChecked();
                showSoftkeys_ = form->softkeysCheck->isChecked();
                diagnostics_ = form->diagnosticsCheck->isChecked();
                hotkeysEnabled_ = form->hotkeysCheck->isChecked();
                hotkeys_ = keys;
                seatLabels_.clear();
                for (int i = 0; i < seatEditors.size(); ++i) {
                    const auto label = seatEditors[i]->text().trimmed();
                    if (!label.isEmpty())
                        seatLabels_.insert(0x2c + i, label);
                }
                savePreferences();
                applyLayoutPreferences();
                refresh();
                dialog->accept();
            });
    connect(form->buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    validate();
    dialog->resize(520, 510);
    dialog->show();
    dialog->activateWindow();
}

void AttendantWindow::syncApplicationActive() {
    const bool active = isVisible() && isActiveWindow() &&
                        QGuiApplication::applicationState() == Qt::ApplicationActive;
    inputActive_ = active;
    if (!active) {
        heldHotkeys_.clear();
        for (auto *key : {ui_->softkey1, ui_->softkey2, ui_->softkey3, ui_->softkey4})
            key->cancelGesture();
    }
    controller_->setApplicationActive(active);
    ui_->joystickPad->setInputActive(active && controller_->modeNumber() == 1);
    ui_->seatPanel->setInputActive(active && controller_->modeNumber() == 2);
}

bool AttendantWindow::event(QEvent *event) {
    const auto type = event->type();
    const auto result = QWidget::event(event);
    if (ui_ && (type == QEvent::WindowActivate || type == QEvent::WindowDeactivate ||
                type == QEvent::Hide || type == QEvent::Show))
        syncApplicationActive();
    if (ui_ && type == QEvent::LanguageChange) {
        applyLayoutPreferences();
        refresh();
    }
    if (geometryReady_ && (type == QEvent::Move || type == QEvent::Resize))
        geometryTimer_.start();
    if (geometryReady_ && type == QEvent::Hide)
        saveWindowGeometry();
    return result;
}

bool AttendantWindow::eventFilter(QObject *object, QEvent *event) {
    if (event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease &&
        event->type() != QEvent::ShortcutOverride)
        return QWidget::eventFilter(object, event);
    const auto *target = qobject_cast<QWidget *>(object);
    if (!target || target->window() != this || !hotkeysEnabled_ || !isVisible() || !inputActive_ ||
        QApplication::activeWindow() != this)
        return QWidget::eventFilter(object, event);
    auto *key = static_cast<QKeyEvent *>(event);
    const int physical = key->key();
    if (event->type() == QEvent::KeyRelease && heldHotkeys_.contains(physical)) {
        const int action = heldHotkeys_.value(physical);
        if (!key->isAutoRepeat()) {
            heldHotkeys_.remove(physical);
            if (action < 4)
                QList<CjsmSoftkey *>{ui_->softkey1, ui_->softkey2, ui_->softkey3,
                                     ui_->softkey4}[action]
                    ->endKeyPress();
        }
        return true;
    }
    auto modifiers = key->modifiers() & ~Qt::KeypadModifier;
    const QKeySequence sequence(QKeyCombination(modifiers, Qt::Key(physical)));
    int action = hotkeys_.indexOf(sequence);
    if (action < 0 && physical == Qt::Key_Plus && modifiers == Qt::ShiftModifier)
        action = hotkeys_.indexOf(QKeySequence(Qt::Key_Plus));
    if (sequence.isEmpty() || action < 0)
        return QWidget::eventFilter(object, event);
    if (action >= 11 && action <= 14) {
        if (controller_->modeNumber() == 2 && event->type() == QEvent::ShortcutOverride) {
            event->accept();
            return true;
        }
        return QWidget::eventFilter(object,
                                    event); // SeatPanel retains hold/release/conflict guards.
    }
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    if (event->type() == QEvent::KeyRelease)
        return true;
    if (key->isAutoRepeat() || heldHotkeys_.contains(physical))
        return true;
    heldHotkeys_.insert(physical, action);
    if (action < 4)
        QList<CjsmSoftkey *>{ui_->softkey1, ui_->softkey2, ui_->softkey3, ui_->softkey4}[action]
            ->beginKeyPress();
    else
        triggerHotkey(action);
    return true;
}

void AttendantWindow::closeEvent(QCloseEvent *event) {
    saveWindowGeometry();
    if (controller_->requestClose())
        event->accept();
    else
        event->ignore();
}
} // namespace attendant
