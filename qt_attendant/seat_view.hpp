#pragma once
#include <QGraphicsView>
#include <QList>
#include <QPixmap>
class QAbstractGraphicsShapeItem;
class QGraphicsPixmapItem;
namespace attendant {
class SeatView final : public QGraphicsView {
    Q_OBJECT
public:
    explicit SeatView(QWidget *parent=nullptr);
    void setDisplay(unsigned mask);
    bool loadReferenceArtwork(const QString &directory={});
    bool referenceArtworkLoaded() const {return !reference_.isEmpty();}
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    struct Part {QAbstractGraphicsShapeItem *item;unsigned mask;};
    QList<Part> parts_;
    struct ReferencePart {QGraphicsPixmapItem *item;QPixmap gray,yellow;unsigned mask;bool arrow=false,backArrow=false;};
    QList<ReferencePart> reference_;
    unsigned display_=0;
};
}
