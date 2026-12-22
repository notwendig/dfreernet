#pragma once
#include <QGraphicsView>
#include <QList>
#include <QColor>
#include "seating_selection.hpp"
class QAbstractGraphicsShapeItem;
class QGraphicsPathItem;
namespace attendant {
class SeatScene3D;
class SeatView final : public QGraphicsView {
    Q_OBJECT
public:
    explicit SeatView(QWidget *parent=nullptr);
    void setDisplay(unsigned mask,SeatAxis axis=SeatAxis::Unknown);
    void setLegrestDownVisible(bool visible);
    bool legrestDownVisible() const {return legrestDownVisible_;}
    bool loadReferenceArtwork(const QString &directory={});
    bool referenceArtworkLoaded() const {return !reference_.isEmpty();}
    void useSharedScene();
    unsigned displayMask() const {return display_;}
    SeatAxis displayAxis() const {return axis_;}
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    struct Part {QAbstractGraphicsShapeItem *item;unsigned mask;};
    QList<Part> parts_;
    struct ReferencePart {QGraphicsPathItem *item;QColor gray,yellow;unsigned mask;bool arrow=false,backArrow=false;QString motion;};
    QList<ReferencePart> reference_;
    unsigned display_=0;
    SeatAxis axis_=SeatAxis::Unknown;
    bool legrestDownVisible_=true;
    SeatScene3D *scene3d_=nullptr;
};
}
