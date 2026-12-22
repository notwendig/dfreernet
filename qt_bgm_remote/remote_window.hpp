#pragma once
#include "attendant_window.hpp"
namespace attendant {
class RemoteClient;
class RemoteUiController;
class RemoteWindow final:public AttendantWindow {
    Q_OBJECT
public:
    explicit RemoteWindow(RemoteClient *,QWidget *parent=nullptr);
private:
    RemoteWindow(RemoteUiController *,QWidget *);
};
}
