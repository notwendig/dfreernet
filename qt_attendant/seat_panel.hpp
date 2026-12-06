#pragma once
#include "seating_selection.hpp"
#include "seating_navigation.hpp"
#include <QElapsedTimer>
#include <QWidget>
#include <QTimer>
#include <QPointer>
#include <QJsonObject>
#include <QSet>
#include <QKeySequence>
#include <QHash>
#include <memory>
class QPushButton;
namespace Ui {class SeatPanel;}
namespace attendant {
class SeatPanel final : public QWidget {
    Q_OBJECT
public:
    explicit SeatPanel(QWidget *parent=nullptr);
    ~SeatPanel() override;
    void setInputActive(bool active);
    void setCursorHotkeys(const QList<QKeySequence> &keys,bool enabled=true);
    void setSelection(SeatAxis axis,quint64 revision=0,const QString &configuredName={},int picture=-1);
    void setAxisDisplays(const QJsonObject &displays);
    void setAvailableAxes(const QJsonObject &available);
    bool loadReferenceArtwork(const QString &directory={});
signals:
    void inputRequested(double x,double y);
protected:
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *target,QEvent *event) override;
private:
    std::unique_ptr<Ui::SeatPanel> ui_;
    QTimer heartbeat_;
    QElapsedTimer clock_;
    SeatingNavigation navigation_;
    quint64 revision_=0;
    QString configuredName_;
    QJsonObject displays_,available_;
    int picture_=-1;
    QPointer<QPushButton> heldButton_;
    QPointer<QPushButton> cursorButton_;
    QSet<int> cursorKeys_;
    bool cursorBlocked_=false,hotkeysEnabled_=true;
    QList<QKeySequence> cursorHotkeys_{QKeySequence(Qt::Key_Left),QKeySequence(Qt::Key_Right),QKeySequence(Qt::Key_Up),QKeySequence(Qt::Key_Down)};
    QHash<int,int> cursorActions_;
    SeatAxis axis_=SeatAxis::Unknown;
    SeatAxis displayAxis_=SeatAxis::Unknown;
    int displayPicture_=0;
    QString displayName_;
    bool active_=false;
    double x_=0,y_=0;
    void begin(QPushButton *button,double x,double y);
    void cancelInput();
    void refresh();
    int picture() const {return picture_>=0?picture_:displays_.value(QString::number(seatAxisCode(axis_))).toInt();}
};
}
