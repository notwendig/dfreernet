#include "joystick_view.hpp"
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QTouchEvent>
#include <QApplication>
#include <QKeyEvent>
#include <QLineF>
#include <QPainterPath>
#include <cmath>

namespace attendant {
namespace {
constexpr qreal joystickRadius=128;
bool startsInsideJoystickCircle(const QGraphicsView *view,const QPointF &position) {
    bool invertible=false;
    const auto point=view->viewportTransform().inverted(&invertible).map(position);
    return invertible&&std::hypot(point.x(),point.y())<=joystickRadius;
}
}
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
    disk_=canvas->addEllipse(-joystickRadius,-joystickRadius,2*joystickRadius,2*joystickRadius,QPen(QColor("#c7d5e8"),2));
    canvas->addEllipse(-64,-64,128,128,QPen(QColor("#d0dced")));
    canvas->addLine(-108,0,108,0,QPen(QColor("#d0dced")));
    canvas->addLine(0,-108,0,108,QPen(QColor("#d0dced")));
    knob_=canvas->addEllipse(-30,-30,60,60,QPen(Qt::white,6));
    refreshColors();
    clock_.start();qApp->installEventFilter(this);
    connect(qApp,&QApplication::focusChanged,this,[this]{if(!cursorActions_.isEmpty())cancelInput();});
    heartbeat_.setInterval(50);heartbeat_.setTimerType(Qt::PreciseTimer);
    connect(&heartbeat_,&QTimer::timeout,this,[this]{
        // This UI timer keeps held input fresh, including neutral while hidden.
        // A stalled GUI cannot refresh the independent controller watchdog.
        if(isEnabled() || !inputActive_) {
            if(!cursorActions_.isEmpty()&&!cursorBlocked_)updateCursorInput();
            const auto axes=armed_&&inputActive_&&isEnabled()?axes_:QPointF();
            emit inputRequested(axes.x(),axes.y());
        }
    });
    heartbeat_.start();
}
void JoystickView::setCursorHotkeys(const QList<QKeySequence> &keys,bool enabled) {
    if(keys.size()!=4||(keys==cursorHotkeys_&&enabled==hotkeysEnabled_))return;
    cancelInput();cursorHotkeys_=keys;hotkeysEnabled_=enabled;
}
void JoystickView::updateCursorInput() {
    double x=0,y=0;
    for(auto it=cursorActions_.cbegin();it!=cursorActions_.cend();++it) {
        const double magnitude=qMin(100.0,10.0+90.0*(clock_.elapsed()-cursorStarts_.value(it.key()))/5000.0);
        switch(it.value()) {
        case 0:x-=magnitude;break;case 1:x+=magnitude;break;
        case 2:y+=magnitude;break;case 3:y-=magnitude;break;
        }
    }
    const auto length=std::hypot(x,y);if(length>100){x*=100/length;y*=100/length;}
    axes_={x,y};
}
bool JoystickView::eventFilter(QObject *target,QEvent *event) {
    if(event->type()!=QEvent::KeyPress&&event->type()!=QEvent::KeyRelease&&event->type()!=QEvent::ShortcutOverride)
        return QGraphicsView::eventFilter(target,event);
    auto *key=static_cast<QKeyEvent *>(event);const int physical=key->key();
    if(event->type()==QEvent::KeyRelease&&cursorActions_.contains(physical)) {
        if(!key->isAutoRepeat()) {
            cursorActions_.remove(physical);cursorStarts_.remove(physical);
            if(cursorActions_.isEmpty())cancelInput();
            else if(!cursorBlocked_){updateCursorInput();emit inputRequested(axes_.x(),axes_.y());}
        }
        event->accept();return true;
    }
    auto *widget=qobject_cast<QWidget *>(target);
    if(!hotkeysEnabled_||!inputActive_||!isEnabled()||!isVisible()||!widget||widget->window()!=window()||
       QApplication::activeWindow()!=window())return QGraphicsView::eventFilter(target,event);
    for(auto *parent=widget;parent&&parent!=window();parent=parent->parentWidget())
        if(parent->inherits("QLineEdit")||parent->inherits("QComboBox")||parent->inherits("QAbstractSpinBox")||
           parent->inherits("QTextEdit")||parent->inherits("QPlainTextEdit"))return QGraphicsView::eventFilter(target,event);
    const QKeySequence sequence(QKeyCombination(key->modifiers()&~Qt::KeypadModifier,Qt::Key(physical)));
    const int action=cursorHotkeys_.indexOf(sequence);
    if(sequence.isEmpty()||action<0)return QGraphicsView::eventFilter(target,event);
    event->accept();
    if(event->type()!=QEvent::KeyPress||key->isAutoRepeat()||cursorActions_.contains(physical))return true;
    if(cursorActions_.isEmpty())cancelInput(); // A fresh keyboard gesture replaces pointer input.
    cursorActions_.insert(physical,action);cursorStarts_.insert(physical,clock_.elapsed());
    if(cursorActions_.values().contains(action^1)) {
        cursorBlocked_=true;armed_=false;axes_={};emit inputRequested(0,0);return true;
    }
    if(!cursorBlocked_) {
        armed_=true;updateCursorInput();emit inputRequested(axes_.x(),axes_.y());
    }
    return true;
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
void JoystickView::setSpeedIndicator(std::optional<double> kmh) {
    if(showSpeedIndicator_&&speedIndicatorKmh_==kmh)return;
    showSpeedIndicator_=true;
    speedIndicatorKmh_=kmh;
    viewport()->update();
}
void JoystickView::drawForeground(QPainter *painter,const QRectF &) {
    if(!showSpeedIndicator_)return;
    constexpr qreal radius=joystickRadius+13;
    constexpr int maxKmh=13;
    const QRectF ring(-radius,-radius,2*radius,2*radius);
    // log(1 + v) keeps 0 on the scale while giving low speeds more room.
    const auto speedSpan=[](double kmh) {
        return 180*std::log1p(qBound(0.0,kmh,double(maxKmh)))/std::log1p(maxKmh);
    };
    const auto drawArc=[&](qreal span,const QColor &color) {
        QPainterPath arc;
        arc.arcMoveTo(ring,180);
        arc.arcTo(ring,180,-span);
        painter->setPen(QPen(color,8,Qt::SolidLine,Qt::RoundCap));
        painter->drawPath(arc);
    };
    painter->save();
    drawArc(180,dark_?QColor("#30475a"):QColor("#c7d5e8"));
    if(speedIndicatorKmh_&&*speedIndicatorKmh_>0)
        drawArc(speedSpan(*speedIndicatorKmh_),dark_?QColor("#52c8ff"):QColor("#245eaa"));
    auto labelFont=painter->font();
    labelFont.setPixelSize(17);
    painter->setFont(labelFont);
    painter->setPen(QPen(dark_?QColor("#bad1e2"):QColor("#24445e"),1.5));
    const auto drawScaleLabel=[&](const QPointF &centre,int kmh) {
        painter->drawText(QRectF(centre.x()-14,centre.y()-12,28,24),
                          Qt::AlignCenter,QString::number(kmh));
    };
    drawScaleLabel({-radius,21},0);
    drawScaleLabel({radius,21},maxKmh);
    for (const int kmh : {1,3,6}) {
        const auto angle=180-speedSpan(kmh);
        const auto tick=QLineF::fromPolar(radius+4,angle).p2();
        const auto inner=QLineF::fromPolar(radius-5,angle).p2();
        painter->drawLine(inner,tick);
        const auto label=QLineF::fromPolar(radius-29,angle).p2();
        drawScaleLabel(label,kmh);
    }
    painter->restore();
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
    cursorActions_.clear();cursorStarts_.clear();cursorBlocked_=false;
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
            cursorActions_.clear();cursorStarts_.clear();cursorBlocked_=false;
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
        if(event->type()==QEvent::TouchEnd || event->type()==QEvent::TouchCancel || touch->points().size()!=1) {
            if(touchId_>=0)cancelInput();
        }
        else {
            const auto &point=touch->points().first();
            if(event->type()==QEvent::TouchBegin) {
                cancelInput();
                armed_=inputActive_&&isEnabled()&&startsInsideJoystickCircle(this,point.position());
                touchId_=armed_?point.id():-1;
            }
            if(touchId_==point.id())updateInput(point.position());
        }
        event->accept();return true;
    }
    if(event->type()==QEvent::UngrabMouse && armed_ && touchId_<0&&cursorActions_.isEmpty())cancelInput();
    return QGraphicsView::viewportEvent(event);
}
void JoystickView::mousePressEvent(QMouseEvent *event) {
    if(event->button()==Qt::LeftButton && inputActive_&&isEnabled()) {
        if(touchId_>=0){event->accept();return;}
        cancelInput();
        if(!startsInsideJoystickCircle(this,event->position())){event->accept();return;}
        armed_=true;touchId_=-1;updateInput(event->position());event->accept();
    } else event->ignore();
}
void JoystickView::mouseMoveEvent(QMouseEvent *event) {
    if(armed_&&touchId_<0&&cursorActions_.isEmpty()&&event->buttons().testFlag(Qt::LeftButton))
        updateInput(event->position());
    event->accept();
}
void JoystickView::mouseReleaseEvent(QMouseEvent *event) {
    if(event->button()==Qt::LeftButton&&armed_&&touchId_<0&&cursorActions_.isEmpty())cancelInput();
    event->accept();
}
}
