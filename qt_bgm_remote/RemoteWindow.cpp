/**
 * @file RemoteWindow.cpp
 * @brief Ble connection and bgm operation window for remote clients.
 */
#include "RemoteWindow.h"
#include "RemoteClient.h"
#include "ui_remote_window.h"
#include <QApplication>
#include <QCloseEvent>
#include <QScopedValueRollback>
#include <QSettings>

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

RemoteWindow::RemoteWindow(RemoteClient *client, QWidget *parent)
    : QWidget(parent), ui_(std::make_unique<Ui::RemoteWindow>()), client_(client) {
    ui_->setupUi(this);
    resize(440, 850);
    ui_->keyEdit->setText(QSettings().value("ble/key").toString());
    connect(client_, &RemoteClient::changed, this, &RemoteWindow::refresh);
    connect(client_, &RemoteClient::devicesChanged, this, [this] {
        ui_->devicesBox->clear();
        ui_->devicesBox->addItems(client_->deviceNames());
    });
    connect(ui_->scanButton, &QPushButton::clicked, client_, &RemoteClient::scan);
    connect(ui_->connectButton, &QPushButton::clicked, this, [this] {
        client_->connectDevice(ui_->devicesBox->currentIndex(), ui_->keyEdit->text());
    });
    connect(ui_->disconnectButton, &QPushButton::clicked, client_, &RemoteClient::disconnectDevice);
    connect(ui_->takeButton, &QPushButton::clicked, this, [this] {
        client_->action(client_->state().flags & ble::Remote ? ble::Operation::Return
                                                             : ble::Operation::Take);
    });
    connect(ui_->modeButton, &QPushButton::clicked, this, [this] {
        client_->setAxes(0, 0);
        client_->action(ble::Operation::Mode);
    });
    connect(ui_->speedButton, &QPushButton::clicked, this, [this] {
        client_->setAxes(0, 0);
        client_->action(ble::Operation::Speed);
    });
    connect(ui_->pauseButton, &QPushButton::clicked, this, [this] {
        client_->action(client_->state().flags & ble::Suspended ? ble::Operation::Resume
                                                                : ble::Operation::Pause);
    });
    connect(ui_->joystick, &JoystickView::inputRequested, this, [this](double x, double y) {
        if (client_->state().mode == 1)
            client_->setAxes(x, y);
    });
    connect(ui_->seatPanel, &SeatPanel::inputRequested, this, [this](double x, double y) {
        if (client_->state().mode == 2)
            client_->setAxes(x, y);
    });
    refresh();
}

RemoteWindow::~RemoteWindow() = default;

void RemoteWindow::refresh() {
    if (refreshing_)
        return;
    QScopedValueRollback<bool> guard(refreshing_, true);
    const auto &state = client_->state();
    const auto names = client_->names();
    const bool ready = client_->ready();
    if (generation_ != state.generation) {
        generation_ = state.generation;
        ui_->joystick->setInputActive(false);
        ui_->seatPanel->setInputActive(false);
        client_->setAxes(0, 0);
    }
    setWindowTitle(text("R-Net Remote"));
    ui_->titleLabel->setText(windowTitle());
    ui_->connectionGroup->setVisible(!ready);
    ui_->linkLabel->setText(client_->message());
    ui_->connectionGroup->setTitle(text("BLE connection"));
    ui_->scanButton->setText(text("Search"));
    ui_->connectButton->setText(text("Connect"));
    ui_->keyEdit->setPlaceholderText(text("Linux connection key (32 hex characters)"));
    const bool remote = state.flags & ble::Remote, owned = state.flags & ble::Owned,
               enabled = state.flags & ble::Enabled;
    ui_->statusLabel->setText(ready ? (owned && !remote ? text("Local control is active")
                                                        : names.value("status").toString())
                                    : QString());
    ui_->takeButton->setText(text(remote ? "Return control" : "Take control"));
    ui_->takeButton->setEnabled(ready && (remote || (enabled && !owned)));
    const bool functions = ready && enabled && owned && remote;
    ui_->modeButton->setEnabled(functions);
    ui_->speedButton->setEnabled(functions);
    const auto profile = names.value("profile").toString();
    const auto mode = names.value("mode").toString();
    auto shorten = [this](const QString &name) {
        return ui_->modeButton->fontMetrics()
            .elidedText(name, Qt::ElideRight, qMax(70, ui_->modeButton->width() - 14))
            .replace("&", "&&");
    };
    ui_->modeButton->setText(shorten(profile.isEmpty() ? text("Profile %1").arg(8) : profile) +
                             "\n" +
                             shorten(mode.isEmpty() ? text("Mode %1").arg(state.mode) : mode));
    ui_->speedButton->setText(text("Speed %1%").arg(state.speed));
    const bool seating = state.mode == 2;
    ui_->joystick->setVisible(!seating);
    ui_->seatPanel->setVisible(seating);
    const bool movement = functions && (state.flags & ble::Held) && active_;
    ui_->joystick->setEnabled(movement && !seating);
    ui_->seatPanel->setEnabled(movement && seating);
    ui_->joystick->setInputActive(movement && !seating);
    ui_->seatPanel->setInputActive(movement && seating);
    ui_->joystick->setDisplayAxes(state.x, state.y);
    const bool ics = names.value("seating_family").toString() == "ics";
    if (ics)
        ui_->seatPanel->setAvailableAxes(names.value("axis_enabled").toObject());
    else
        ui_->seatPanel->setAxisDisplays(names.value("axis_displays").toObject());
    const bool matching = names.value("axis_picture_code").toInt(-1) == state.axis &&
                          names.value("axis_picture_revision").toInt(-1) == state.revision;
    ui_->seatPanel->setSelection(seatAxisFromCode(state.axis), state.revision,
                                 names.value("axis").toString(),
                                 ics ? (matching ? names.value("axis_picture").toInt(0) : 0) : -1);
    ui_->pauseButton->setEnabled(
        ready && (!(state.flags & ble::Suspended) || (state.flags & ble::CanResume)));
    ui_->pauseButton->setText(
        text(state.flags & ble::Suspended ? "Resume control" : "Suspend control"));
    ui_->disconnectButton->setEnabled(ready);
    ui_->disconnectButton->setText(text("Disconnect"));
}

void RemoteWindow::syncActive() {
    active_ = isVisible() && isActiveWindow() &&
              QGuiApplication::applicationState() == Qt::ApplicationActive;
    ui_->joystick->setInputActive(false);
    ui_->seatPanel->setInputActive(false);
    client_->setAxes(0, 0);
    client_->setForeground(active_);
    refresh();
}

bool RemoteWindow::event(QEvent *event) {
    const auto type = event->type();
    const auto result = QWidget::event(event);
    if (ui_ && (type == QEvent::Show || type == QEvent::Hide || type == QEvent::WindowActivate ||
                type == QEvent::WindowDeactivate))
        syncActive();
    if (ui_ && type == QEvent::LanguageChange)
        refresh();
    return result;
}

void RemoteWindow::closeEvent(QCloseEvent *event) {
    client_->setForeground(false);
    client_->disconnectDevice();
    event->accept();
}
} // namespace attendant
