#include "seat_view.hpp"
#include <QGraphicsScene>
#include <QGraphicsPathItem>
#include <QGraphicsPolygonItem>
#include <QPainterPath>
#include <QResizeEvent>
#include <QGraphicsPixmapItem>
#include <QCoreApplication>
#include <QDir>
#include <QImage>
#include <functional>

namespace attendant {
SeatView::SeatView(QWidget *parent):QGraphicsView(parent) {
    setScene(new QGraphicsScene(this));setSceneRect(0,0,300,275);
    setRenderHint(QPainter::Antialiasing);setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setStyleSheet("background: transparent; border: none;");setFocusPolicy(Qt::NoFocus);
    setMinimumSize(170,180);
    // Original vector drawing; no handbook image is copied into the app.
    scene()->addRect(0,0,300,275,Qt::NoPen,QColor("#101b27"));
    const QPen edge(QColor("#758292"),2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin);
    auto polygon=[&](std::initializer_list<QPointF> points,unsigned mask) {
        auto *item=scene()->addPolygon(QPolygonF(QList<QPointF>(points)),edge);parts_.append({item,mask});return item;
    };
    // Axis Display is a six-bit picture mask, independent of axis name/code.
    const unsigned back=1,tiltArrow=2,seat=4,right=8,left=16,liftArrow=32;
    polygon({{117,238},{185,229},{222,242},{154,253}},0); // base
    polygon({{150,186},{168,184},{168,237},{150,240}},0);
    polygon({{157,185},{166,183},{166,217},{157,219}},0);
    QPainterPath backrest;backrest.moveTo(174,135);backrest.lineTo(182,48);
    backrest.cubicTo(184,27,204,24,228,28);backrest.cubicTo(249,31,255,41,251,59);
    backrest.lineTo(235,149);backrest.cubicTo(218,159,194,152,174,135);backrest.closeSubpath();
    auto *backItem=scene()->addPath(backrest,edge);parts_.append({backItem,back});
    QPainterPath seams;seams.moveTo(199,34);seams.cubicTo(188,65,191,116,186,139);
    seams.moveTo(194,89);seams.lineTo(237,98);scene()->addPath(seams,QPen(QColor("#657384"),1.5));
    polygon({{84,153},{174,137},{233,151},{145,170}},seat);
    polygon({{84,153},{145,170},{145,188},{86,173}},seat);
    polygon({{145,170},{233,151},{231,170},{145,188}},seat);
    polygon({{91,178},{109,182},{98,212},{81,208}},right);
    polygon({{122,186},{141,191},{130,222},{112,217}},left);
    polygon({{81,208},{98,212},{89,237},{73,231}},right);
    polygon({{112,217},{130,222},{121,246},{105,241}},left);
    polygon({{47,231},{73,225},{101,234},{75,243}},right);
    polygon({{47,231},{75,243},{75,251},{47,239}},right);
    polygon({{78,244},{105,236},{134,246},{107,257}},left);
    polygon({{78,244},{107,257},{107,265},{78,252}},left);
    // Direction symbols describe the UI, not measured travel or limit status.
    polygon({{29,105},{17,123},{25,123},{25,145},{33,145},{33,123},{41,123}},liftArrow);
    polygon({{29,190},{17,172},{25,172},{25,150},{33,150},{33,172},{41,172}},liftArrow);
    QPainterPath tilt;tilt.moveTo(50,110);tilt.cubicTo(50,75,72,51,105,48);
    tilt.lineTo(105,39);tilt.lineTo(123,52);tilt.lineTo(105,65);tilt.lineTo(105,56);
    tilt.cubicTo(77,59,58,80,58,110);tilt.closeSubpath();
    parts_.append({scene()->addPath(tilt,edge),tiltArrow});
    for(const auto &part:parts_)part.item->setData(0,part.mask);
    setDisplay(0);
}
void SeatView::setDisplay(unsigned mask) {
    if(mask>63)mask=0;
    display_=mask;
    for(const auto &part:parts_) {
        const bool selected=part.mask&mask;
        part.item->setData(1,selected);
        part.item->setBrush(QColor(selected?"#edf431":"#a7b1bd"));
        part.item->setPen(QPen(QColor(selected?"#b7c222":"#758292"),2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    }
    for(const auto &part:reference_) {
        const bool selected=part.backArrow?mask==1:bool(part.mask&mask);
        part.item->setPixmap(selected?part.yellow:part.gray);
        part.item->setVisible(!part.arrow||selected);part.item->setData(1,selected);
    }
}
bool SeatView::loadReferenceArtwork(const QString &directory) {
    if(referenceArtworkLoaded())return true;
    QString folder=directory;
    if(folder.isEmpty()) {
        folder=qEnvironmentVariable("RNET_SEATING_ARTWORK");
        if(folder.isEmpty()) {
            folder=QCoreApplication::applicationDirPath()+"/attendant-seating-artwork";
            if(!QDir(folder).exists())folder=QCoreApplication::applicationDirPath()+"/../attendant-seating-artwork";
        }
    }
    const QImage lift(folder+"/lift.png"),back(folder+"/recline.png"),tilt(folder+"/tilt.png"),legs(folder+"/legs.png");
    for(const auto *image:{&lift,&back,&tilt,&legs})if(image->size()!=QSize(159,213))return false;
    struct Sprite {QImage gray,yellow;QRect bounds;unsigned mask;bool arrow,backArrow;};
    QList<Sprite> sprites;
    const auto yellow=[](QColor c){return c.red()>150&&c.green()>140&&c.blue()<135;};
    auto make=[&](const QImage &normal,const QImage &selected,QRect area,unsigned mask,bool arrow=false,bool backArrow=false,std::function<bool(int,int)> include={}) {
        QImage gray(normal.size(),QImage::Format_ARGB32),gold(gray.size(),gray.format());gray.fill(Qt::transparent);gold.fill(Qt::transparent);QRect bounds;
        for(int y=area.top();y<=area.bottom();++y)for(int x=area.left();x<=area.right();++x) {
            if(include&&!include(x,y))continue;
            const auto color=normal.pixelColor(x,y);
            const int hi=qMax(color.red(),qMax(color.green(),color.blue())),lo=qMin(color.red(),qMin(color.green(),color.blue()));
            // Arrows contain white antialiasing as well as yellow; dropping
            // those pixels would break their shafts at the PDF's small size.
            if(arrow?hi<=110:lo<=70||hi-lo>=40)continue;
            gray.setPixelColor(x,y,arrow?QColor("#a7b1bd"):color);
            const auto highlight=selected.pixelColor(x,y);gold.setPixelColor(x,y,yellow(highlight)?highlight:color);
            bounds|=QRect(x,y,1,1);
        }
        if(bounds.isEmpty())return false;
        sprites.append({gray.copy(bounds),gold.copy(bounds),bounds,mask,arrow,backArrow});return true;
    };
    // Alpha stencils come from unselected gray parts of the same PDF chair.
    // They exclude the printed battery, labels, background and unrelated arrows.
    if(!make(lift,back,QRect(76,44,65,73),1)||!make(back,lift,QRect(35,112,87,29),4)||
       !make(lift,legs,QRect(20,140,55,28),8,false,false,[](int x,int){return x<45;})||
       !make(lift,legs,QRect(20,140,55,28),16,false,false,[](int x,int){return x>=45;})||
       !make(lift,lift,QRect(35,70,20,45),32,true)||!make(tilt,tilt,QRect(22,65,43,35),2,true)||
       !make(back,back,QRect(43,69,46,25),1,true,true))return false;
    for(auto *item:scene()->items())item->hide();
    setSceneRect(15,42,130,130);scene()->addRect(sceneRect(),Qt::NoPen,QColor("#101b27"));
    for(const auto &sprite:sprites) {
        auto *item=scene()->addPixmap(QPixmap::fromImage(sprite.gray));item->setPos(sprite.bounds.topLeft());
        item->setTransformationMode(Qt::SmoothTransformation);item->setData(0,sprite.mask);
        reference_.append({item,QPixmap::fromImage(sprite.gray),QPixmap::fromImage(sprite.yellow),sprite.mask,sprite.arrow,sprite.backArrow});
    }
    setDisplay(display_);fitInView(sceneRect(),Qt::KeepAspectRatio);return true;
}
void SeatView::resizeEvent(QResizeEvent *event) {QGraphicsView::resizeEvent(event);fitInView(sceneRect(),Qt::KeepAspectRatio);}
}
