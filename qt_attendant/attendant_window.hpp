#pragma once
#include <QWidget>
#include <memory>
namespace Ui {class AttendantWindow;}
namespace attendant {
class AttendantController;
class AttendantWindow final : public QWidget {
    Q_OBJECT
public:
    explicit AttendantWindow(AttendantController *controller,QWidget *parent=nullptr);
    ~AttendantWindow() override;
    void syncApplicationActive();
    void setBleStatus(const QString &status,bool error=false);
protected:
    bool event(QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
private:
    std::unique_ptr<Ui::AttendantWindow> ui_;
    AttendantController *controller_;
    bool inputActive_=false,refreshing_=false;
    void refresh();
};
}
