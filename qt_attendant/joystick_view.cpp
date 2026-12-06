#include "joystick_view.hpp"
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QTouchEvent>
#include <cmath>

namespace attendant {
JoystickView::JoystickView(QWidget *parent):QGraphicsView(parent) {
    auto *canvas=new QGraphicsScene(this);setScene(canvas);
    setSceneRect(-150,-150,300,300);
    setRenderHint(QPainter::Antialiasing);
    setFrameShape(QFrame::NoFrame);setBackgroundBrush(Qt::transparent);
    setStyleSheet("background: transparent; border: none;");
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::StrongFocus);
    setAccessibleName(QCoreApplication::translate("RNet","Joystick"));
    setMinimumSize(180,180);
    viewport()->setAttribute(Qt::WA_AcceptTouchEvents);
    disk_=canvas->addEllipse(-128,-128,256,256,QPen(QColor("#c7d5e8"),2));
    canvas->addEllipse(-64,-64,128,128,QPen(QColor("#d0dced")));
    canvas->addLine(-108,0,108,0,QPen(QColor("#d0dced")));
    canvas->addLine(0,-108,0,108,QPen(QColor("#d0dced")));
    knob_=canvas->addEllipse(-30,-30,60,60,QPen(Qt::white,6));
    refreshColors();
    heartbeat_.setInterval(50);heartbeat_.setTimerType(Qt::PreciseTimer);
    connect(&heartbeat_,&QTimer::timeout,this,[this]{
        // This UI timer keeps held input fresh, including neutral while hidden.
        // A stalled GUI cannot refresh the independent controller watchdog.
        if(isEnabled() || !inputActive_) {
            const auto axes=armed_&&inputActive_&&isEnabled()?axes_:QPointF();
            emit inputRequested(axes.x(),axes.y());
        }
    });
    heartbeat_.start();
}
void JoystickView::setInputActive(bool active) {
    if(inputActive_==active)return;
    inputActive_=active;cancelInput();
}
void JoystickView::setDisplayAxes(double x,double y) {
    if(!std::isfinite(x)||!std::isfinite(y))x=y=0;
    const auto length=std::hypot(x,y);
    if(length>100){x*=100/length;y*=100/length;}
    knob_->setPos(x,-y);
}
void JoystickView::refreshColors() {
    disk_->setBrush(QColor(dark_?"#142b3a":isEnabled()?"#edf3fc":"#f1f3f6"));
    knob_->setBrush(QColor(isEnabled()?(dark_?"#38b6eb":"#245eaa"):"#8794a6"));
}
void JoystickView::setDarkTheme(bool dark) {
    dark_=dark;
    for(auto *item:scene()->items())if(item!=knob_) {
        const QPen pen(QColor(dark?"#426278":"#c7d5e8"),item==disk_?3:1);
        if(auto *line=dynamic_cast<QGraphicsLineItem *>(item))line->setPen(pen);
        else if(auto *ellipse=dynamic_cast<QGraphicsEllipseItem *>(item))ellipse->setPen(pen);
    }
    refreshColors();
}
void JoystickView::cancelInput() {
    armed_=false;touchId_=-1;axes_={};emit inputRequested(0,0);
}
void JoystickView::updateInput(const QPointF &position) {
    if(!armed_||!inputActive_||!isEnabled())return;
    auto point=mapToScene(position.toPoint());double x=point.x(),y=-point.y();
    auto length=std::hypot(x,y);if(length>100){x*=100/length;y*=100/length;}
    axes_={x,y};emit inputRequested(x,y);
}
void JoystickView::resizeEvent(QResizeEvent *event) {
    QGraphicsView::resizeEvent(event);fitInView(sceneRect(),Qt::KeepAspectRatio);
}
void JoystickView::changeEvent(QEvent *event) {
    QGraphicsView::changeEvent(event);
    if(event->type()==QEvent::EnabledChange) {
        refreshColors();
        if(!isEnabled()) {
            armed_=false;touchId_=-1;axes_={};
            // Avoid reentering controller.changed while its UI is refreshed.
            QTimer::singleShot(0,this,[this]{if(!armed_)emit inputRequested(0,0);});
        }
    }
}
bool JoystickView::viewportEvent(QEvent *event) {
    if(event->type()==QEvent::TouchBegin || event->type()==QEvent::TouchUpdate ||
       event->type()==QEvent::TouchEnd || event->type()==QEvent::TouchCancel) {
        auto *touch=static_cast<QTouchEvent *>(event);
        if(event->type()==QEvent::TouchEnd || event->type()==QEvent::TouchCancel || touch->points().size()!=1)cancelInput();
        else {
            const auto &point=touch->points().first();
            if(event->type()==QEvent::TouchBegin) {
                armed_=inputActive_&&isEnabled();touchId_=armed_?point.id():-1;
            }
            if(touchId_==point.id())updateInput(point.position());
        }
        event->accept();return true;
    }
    if(event->type()==QEvent::UngrabMouse && armed_ && touchId_<0)cancelInput();
    return QGraphicsView::viewportEvent(event);
}
void JoystickView::mousePressEvent(QMouseEvent *event) {
    if(event->button()==Qt::LeftButton && inputActive_&&isEnabled()) {
        armed_=true;touchId_=-1;updateInput(event->position());event->accept();
    } else event->ignore();
}
void JoystickView::mouseMoveEvent(QMouseEvent *event) {
    if(armed_ && event->buttons().testFlag(Qt::LeftButton))updateInput(event->position());
    event->accept();
}
void JoystickView::mouseReleaseEvent(QMouseEvent *event) {
    if(event->button()==Qt::LeftButton)cancelInput();
    event->accept();
}
}
