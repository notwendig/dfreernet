#pragma once
#include <QWidget>

namespace attendant {
class BatteryGauge final : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int percent READ percent WRITE setPercent)
public:
    explicit BatteryGauge(QWidget *parent=nullptr);
    int percent() const {return percent_;}
    void setPercent(int value);
    QSize sizeHint() const override {return {138,10};}
protected:
    void paintEvent(QPaintEvent *) override;
    void changeEvent(QEvent *) override;
private:
    int percent_=-1;
    void updateDescription();
};
}
