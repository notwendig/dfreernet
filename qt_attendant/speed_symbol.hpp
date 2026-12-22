#pragma once
#include <QPainter>

namespace attendant {
inline void drawSpeedSymbol(QPainter &painter,const QRectF &rect,bool faster,bool enabled) {
    painter.save();
    painter.translate(rect.topLeft());
    painter.scale(rect.width()/24,rect.height()/24);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor color=faster?QColor("#65e68b"):QColor("#ff784e");
    painter.setPen(Qt::NoPen);
    painter.setBrush(enabled?color:color.darker(155));
    if(faster) {
        painter.drawEllipse(QRectF(3,10,14,9));
        painter.drawEllipse(QRectF(13,7,9,7));
        painter.drawEllipse(QRectF(4,9,4,4));
        painter.save();
        painter.translate(15,9);
        painter.rotate(-37);
        painter.drawEllipse(QRectF(-1.6,-8,3.2,9));
        painter.restore();
        painter.save();
        painter.translate(18,9);
        painter.rotate(-20);
        painter.drawEllipse(QRectF(-1.4,-8,2.8,9));
        painter.restore();
        painter.drawEllipse(QRectF(7,17,7,3));
        painter.drawEllipse(QRectF(15,15,6,3));
    } else {
        painter.drawEllipse(QRectF(3,7,15,10));
        painter.drawEllipse(QRectF(17,11,6,5));
        painter.drawEllipse(QRectF(5,15,4,4));
        painter.drawEllipse(QRectF(13,15,4,4));
        painter.drawPolygon(QPolygonF({{1,15},{5,12},{6,16}}));
    }
    painter.setBrush(QColor("#162e40"));
    painter.drawEllipse(faster?QRectF(18.5,9,1.5,1.5):QRectF(20,12,1.3,1.3));
    if(!faster) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(QColor("#162e40"),1.1,Qt::SolidLine,Qt::RoundCap));
        painter.drawArc(QRectF(6,9,9,7),20*16,140*16);
    }
    painter.restore();
}
}
