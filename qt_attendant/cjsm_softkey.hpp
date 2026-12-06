#pragma once
#include <QPushButton>
#include <QTimer>
namespace attendant {
// A release selects the first function; holding selects the second once.
// Reconfiguration and loss of input focus cancel the entire gesture.
class CjsmSoftkey final : public QPushButton {
    Q_OBJECT
public:
    explicit CjsmSoftkey(QWidget *parent=nullptr);
    void configure(int first,int second,int holdMs,const QString &firstName,const QString &secondName,bool right);
    void cancelGesture();
    void setHotkeyHint(const QString &hint){if(hint_!=hint){hint_=hint;setAccessibleDescription(hint);update();}}
    void beginKeyPress();
    void endKeyPress();
signals:
    void functionRequested(int function);
protected:
    void paintEvent(QPaintEvent *) override;
    bool event(QEvent *) override;
private:
    QTimer hold_;
    QString hint_;
    int first_=255,second_=255,delay_=1000;
    bool right_=false,armed_=false,timed_=false;
};
}
