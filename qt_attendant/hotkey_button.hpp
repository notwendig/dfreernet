#pragma once
#include <QPushButton>
namespace attendant {
// Visual key hint only: no implicit Alt mnemonic or additional shortcut.
class HotkeyButton final : public QPushButton {
public:
    explicit HotkeyButton(QWidget *parent=nullptr):QPushButton(parent){}
    void setHotkeyHint(const QString &hint){if(hint_!=hint){hint_=hint;setAccessibleDescription(hint);update();}}
protected:
    bool event(QEvent *) override;
    void paintEvent(QPaintEvent *) override;
private:
    QString hint_;
};
}
