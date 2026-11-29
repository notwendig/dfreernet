#pragma once
#include <QGraphicsView>
#include <QList>
class QAbstractGraphicsShapeItem;
namespace attendant {
class SeatView final : public QGraphicsView {
    Q_OBJECT
public:
    explicit SeatView(QWidget *parent=nullptr);
    void setDisplay(unsigned mask);
protected:
    void resizeEvent(QResizeEvent *event) override;
private:
    struct Part {QAbstractGraphicsShapeItem *item;unsigned mask;};
    QList<Part> parts_;
};
}
