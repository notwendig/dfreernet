#pragma once
#include <QGraphicsView>
#include <QTimer>

class QGraphicsEllipseItem;
namespace attendant {
class JoystickView final : public QGraphicsView {
    Q_OBJECT
public:
    explicit JoystickView(QWidget *parent=nullptr);
    void setInputActive(bool active);
    void setDisplayAxes(double x,double y);
    void setDarkTheme(bool dark);
signals:
    void inputRequested(double x,double y);
protected:
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool viewportEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
private:
    QGraphicsEllipseItem *disk_,*knob_;
    QTimer heartbeat_;
    bool inputActive_=false,armed_=false,dark_=false;
    int touchId_=-1;
    QPointF axes_;
    void updateInput(const QPointF &viewportPosition);
    void cancelInput();
    void refreshColors();
};
}
