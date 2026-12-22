#pragma once
#include <QGraphicsView>
#include <QTimer>
#include <QElapsedTimer>
#include <QHash>
#include <QKeySequence>
#include <optional>

class QGraphicsEllipseItem;
namespace attendant {
class JoystickView final : public QGraphicsView {
    Q_OBJECT
public:
    explicit JoystickView(QWidget *parent=nullptr);
    void setInputActive(bool active);
    void setDisplayAxes(double x,double y);
    void setDarkTheme(bool dark);
    void setSpeedIndicator(std::optional<double> kmh);
    void setCursorHotkeys(const QList<QKeySequence> &keys,bool enabled=true);
signals:
    void inputRequested(double x,double y);
protected:
    void drawForeground(QPainter *painter,const QRectF &rect) override;
    bool eventFilter(QObject *target,QEvent *event) override;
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
    bool showSpeedIndicator_=false;
    std::optional<double> speedIndicatorKmh_;
    QPointF axes_;
    QList<QKeySequence> cursorHotkeys_;
    QHash<int,int> cursorActions_;
    QHash<int,qint64> cursorStarts_;
    QElapsedTimer clock_;
    bool hotkeysEnabled_=true,cursorBlocked_=false;
    void updateInput(const QPointF &viewportPosition);
    void updateCursorInput();
    void cancelInput();
    void refreshColors();
};
}
