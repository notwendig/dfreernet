#pragma once
#include <QWidget>
#include <memory>
namespace Ui {class RemoteWindow;}
namespace attendant {
class RemoteClient;
class RemoteWindow final:public QWidget {
    Q_OBJECT
public:
    explicit RemoteWindow(RemoteClient *,QWidget *parent=nullptr);
    ~RemoteWindow() override;
protected:
    bool event(QEvent *) override;
    void closeEvent(QCloseEvent *) override;
private:
    std::unique_ptr<Ui::RemoteWindow> ui_;
    RemoteClient *client_;
    bool active_=false,refreshing_=false;
    quint32 generation_=0;
    void refresh();
    void syncActive();
};
}
