#pragma once
#include <QWidget>
#include <QTimer>

namespace attendant {
class BatteryGauge final : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int percent READ percent WRITE setPercent)
public:
    explicit BatteryGauge(QWidget *parent=nullptr);
    int percent() const {return percent_;}
    void setPercent(int value);
    void setReading(int percent,int flashBars,bool audibleAlarm);
    bool warningActive() const;
    QSize sizeHint() const override {return {138,10};}
signals:
    void alarmRequested();
protected:
    void paintEvent(QPaintEvent *) override;
    void changeEvent(QEvent *) override;
private:
    int percent_=-1;
    int flashBars_=0;
    bool audibleAlarm_=false;
    bool flashBright_=true;
    QTimer flashTimer_;
    void updateDescription();
};
}
