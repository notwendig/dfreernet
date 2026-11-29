#include "attendant_window.hpp"
#include "attendant_controller.hpp"
#include "ui_attendant_window.h"
#include <QApplication>
#include <QCloseEvent>
#include <QScopedValueRollback>
#include <QLayout>

namespace attendant {
namespace {QString text(const char *value){return QCoreApplication::translate("RNet",value);}}
AttendantWindow::AttendantWindow(AttendantController *controller,QWidget *parent)
    :QWidget(parent),ui_(std::make_unique<Ui::AttendantWindow>()),controller_(controller) {
    ui_->setupUi(this);
    connect(controller_,&AttendantController::changed,this,&AttendantWindow::refresh);
    connect(controller_,&AttendantController::closeReady,this,&QWidget::close);
    connect(ui_->joystickPad,&JoystickView::inputRequested,this,[this](double x,double y){if(controller_->modeNumber()==1)controller_->setAxes(x,y);});
    connect(ui_->seatPanel,&SeatPanel::inputRequested,this,[this](double x,double y){if(controller_->modeNumber()==2)controller_->setAxes(x,y);});
    connect(ui_->takeControlButton,&QPushButton::clicked,controller_,[this]{
        if(controller_->remoteInputActive())controller_->endRemoteInput();else controller_->toggleDrivingControl();
    });
    connect(ui_->profileButton,&QPushButton::clicked,controller_,&AttendantController::nextProfile);
    connect(ui_->speedButton,&QPushButton::clicked,controller_,&AttendantController::nextSpeed);
    refresh();
}
AttendantWindow::~AttendantWindow()=default;
void AttendantWindow::setBleStatus(const QString &status,bool error) {
    ui_->bleStatusLabel->setText(status);
    ui_->bleStatusLabel->setVisible(!status.isEmpty());
    ui_->bleStatusLabel->setStyleSheet(error?"color: #a72c28; font-weight: bold;":"color: #526b87;");
    refresh();
}
void AttendantWindow::refresh() {
    if(refreshing_)return;
    const QScopedValueRollback guard(refreshing_,true);
    setWindowTitle(text("R-Net Control"));ui_->titleLabel->setText(windowTitle());
    ui_->canLabel->setText(controller_->canInterface()+" · "+controller_->canCount());
    ui_->controlStatus->setText(controller_->statusText());
    const QString statusStyle=controller_->attendantControl()?"color: #13744b; font-weight: bold;":"color: #526b87; font-weight: bold;";
    if(ui_->controlStatus->styleSheet()!=statusStyle)ui_->controlStatus->setStyleSheet(statusStyle);
    ui_->takeControlButton->setEnabled(controller_->controlsEnabled()||controller_->remoteInputActive());
    ui_->takeControlButton->setText(text(controller_->attendantControl()||controller_->remoteInputActive()?"Return control":"Take control"));
    const bool functions=controller_->controlsEnabled()&&!controller_->remoteInputActive()&&(!controller_->canTxAllowed()||controller_->attendantControl());
    ui_->profileButton->setEnabled(functions);ui_->speedButton->setEnabled(functions);
    const auto profileName=controller_->configuredProfileName().isEmpty()?text("Profile %1").arg(controller_->profile()):controller_->configuredProfileName();
    const auto modeName=controller_->configuredModeName().isEmpty()?text("Mode %1").arg(controller_->modeNumber()):controller_->configuredModeName();
    const int width=qMax(100,ui_->profileButton->width()-20);
    auto shortened=[&](const QString &value){return ui_->profileButton->fontMetrics().elidedText(value,Qt::ElideRight,width).replace("&","&&");};
    ui_->profileButton->setText(shortened(profileName)+"\n"+shortened(modeName));
    const auto tooltip=profileName+" ("+text("Profile %1").arg(controller_->profile())+")\n"+modeName+" ("+text("Mode %1").arg(controller_->modeNumber())+")";
    ui_->profileButton->setToolTip("<qt>"+tooltip.toHtmlEscaped().replace("\n","<br>")+"</qt>");
    ui_->speedButton->setText(text("Speed %1%").arg(controller_->inputLimit()));
    const bool seating=controller_->modeNumber()==2;
    const bool canMove=controller_->controlsEnabled()&&controller_->attendantControl()&&!controller_->remoteInputActive();
    ui_->joystickPad->setVisible(!seating);ui_->seatPanel->setVisible(seating);
    ui_->joystickPad->setEnabled(canMove&&!seating);
    if(controller_->usesIcsSeating())ui_->seatPanel->setAvailableAxes(controller_->seatAvailabilityMap());
    else ui_->seatPanel->setAxisDisplays(controller_->seatDisplayMap());
    ui_->seatPanel->setSelection(controller_->seatAxis(),controller_->seatSelectionRevision(),controller_->configuredAxisName(),
                                controller_->usesIcsSeating()?int(controller_->seatPictureMask()):-1);
    ui_->seatPanel->setEnabled(canMove&&seating);
    ui_->joystickPad->setInputActive(inputActive_&&!seating);
    ui_->seatPanel->setInputActive(inputActive_&&seating);
    ui_->joystickPad->setDisplayAxes(controller_->inputX(),controller_->inputY());
    ui_->axesLabel->setText(QString("X %1   Y %2").arg(controller_->outputX()).arg(controller_->outputY()));
    ui_->sentLabel->setText(controller_->canTxAllowed()?text("Sent: %1").arg(controller_->canTxCount()):text("Simulation"));
    const auto detail=controller_->remoteInputActive()?text("BLE remote control active; local return remains available"):controller_->detail();
    ui_->detailLabel->setText(detail);ui_->detailLabel->setVisible(!detail.isEmpty());
    // The seating panel needs more vertical space than the joystick. Respect
    // the active Designer layout's minimum instead of compressing its labels.
    const auto required=layout()->minimumSize().expandedTo(QSize(440,370));
    if(minimumSize()!=required)setMinimumSize(required);
}
void AttendantWindow::syncApplicationActive() {
    const bool active=isVisible()&&isActiveWindow()&&QGuiApplication::applicationState()==Qt::ApplicationActive;
    inputActive_=active;
    controller_->setApplicationActive(active);
    ui_->joystickPad->setInputActive(active&&controller_->modeNumber()==1);
    ui_->seatPanel->setInputActive(active&&controller_->modeNumber()==2);
}
bool AttendantWindow::event(QEvent *event) {
    const auto type=event->type();const auto result=QWidget::event(event);
    if(ui_ && (type==QEvent::WindowActivate || type==QEvent::WindowDeactivate || type==QEvent::Hide || type==QEvent::Show))syncApplicationActive();
    if(ui_ && type==QEvent::LanguageChange)refresh();
    return result;
}
void AttendantWindow::closeEvent(QCloseEvent *event) {
    if(controller_->requestClose())event->accept();else event->ignore();
}
}
