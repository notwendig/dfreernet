#include "battery_gauge.hpp"
#include <QCoreApplication>
#include <QEvent>
#include <QPainter>

namespace attendant {
namespace {QString text(const char *value){return QCoreApplication::translate("RNet",value);}}
BatteryGauge::BatteryGauge(QWidget *parent):QWidget(parent) {
    setMinimumSize(100,10);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
    setFocusPolicy(Qt::NoFocus);setAttribute(Qt::WA_TransparentForMouseEvents);updateDescription();
    flashTimer_.setInterval(500);
    connect(&flashTimer_,&QTimer::timeout,this,[this]{flashBright_=!flashBright_;update();});
}
void BatteryGauge::setPercent(int value) {
    setReading(value,flashBars_,audibleAlarm_);
}
bool BatteryGauge::warningActive() const {
    return percent_>=0&&flashBars_>0&&(percent_+9)/10<=flashBars_;
}
void BatteryGauge::setReading(int percent,int flashBars,bool audibleAlarm) {
    if(percent<0||percent>100)percent=-1;
    if(flashBars<1||flashBars>10)flashBars=0;
    if(percent==percent_&&flashBars==flashBars_&&audibleAlarm==audibleAlarm_)return;
    const bool wasWarning=warningActive();
    const bool wasAudible=audibleAlarm_;
    percent_=percent;
    flashBars_=flashBars;
    audibleAlarm_=audibleAlarm;
    const bool warning=warningActive();
    if(warning!=wasWarning) {
        flashBright_=true;
        if(warning)flashTimer_.start();
        else flashTimer_.stop();
    }
    updateDescription();update();
    if(warning&&audibleAlarm_&&(!wasWarning||!wasAudible))emit alarmRequested();
}
void BatteryGauge::updateDescription() {
    setAccessibleName(text("Battery"));
    const auto description=percent_<0?text("Waiting for battery data"):
        text(warningActive()?"Low battery: %1%":"Battery: %1%").arg(percent_);
    setAccessibleDescription(description);setToolTip(description);
}
void BatteryGauge::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if(event->type()==QEvent::LanguageChange){updateDescription();update();}
}
void BatteryGauge::paintEvent(QPaintEvent *) {
    QPainter p(this);p.setRenderHint(QPainter::Antialiasing);
    const qreal top=(height()-8)/2.0;
    const bool warning=warningActive();
    p.setPen(QPen(QColor(warning?(flashBright_?"#ff6868":"#803f48"):"#65717c"),1));
    p.setBrush(QColor("#101b27"));
    p.drawRect(QRectF(0.5,top+0.5,width()-1,7));
    p.setPen(Qt::NoPen);
    const qreal step=(width()-4)/10.0;
    const int lit=percent_<0||(warning&&!flashBright_)?0:(percent_+9)/10;
    for(int segment=0;segment<10;++segment) {
        const QRectF cell(2+segment*step,top+2,step-1.5,4);
        const QColor color=segment>=lit?QColor("#72777b"):
            QColor(segment<3?"#ed5858":segment<7?"#efcf45":"#49c875");
        p.fillRect(cell,color);
    }
}
}
