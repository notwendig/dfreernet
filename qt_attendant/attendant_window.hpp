#pragma once
#include <QWidget>
#include <QTimer>
#include <QKeySequence>
#include <QHash>
#include <memory>
namespace Ui {class AttendantWindow;}
namespace attendant {
class BgmUiController;
class SeatScene3D;
class AttendantWindow : public QWidget {
    Q_OBJECT
public:
    explicit AttendantWindow(BgmUiController *controller,QWidget *parent=nullptr);
    ~AttendantWindow() override;
    void syncApplicationActive();
    void setBleEnabled(bool enabled);
    void setBleStatus(const QString &status,bool error=false);
    void captureScreenshot(const QString &path);
signals:
    void screenshotSaved(bool success);
    void bleEnabledRequested(bool enabled);
protected:
    bool event(QEvent *event) override;
    bool eventFilter(QObject *object,QEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
private:
    std::unique_ptr<Ui::AttendantWindow> ui_;
    BgmUiController *controller_;
    bool inputActive_=false,refreshing_=false;
    QString softkeyNotice_;
    QString bleStatus_;
    bool bleError_=false;
    QTimer noticeTimer_;
    int softkeyMode_=-1;
    bool compact_=true,showSoftkeys_=true,diagnostics_=false,hotkeysEnabled_=true,geometryReady_=false;
    QList<QKeySequence> hotkeys_;
    QHash<unsigned,QString> seatLabels_;
    QHash<int,int> heldHotkeys_;
    QTimer geometryTimer_;
    SeatScene3D *guiScene_=nullptr;
    QTimer guiRenderTimer_;
    double speedKmhPerCount_=0;
    void renderGuiScene();
    void loadPreferences();
    void savePreferences();
    void applyLayoutPreferences();
    void saveWindowGeometry();
    void cancelLocalInput();
    void triggerHotkey(int action);
    void refresh();
    void showSoftkeySettings();
    void requestSoftkey(int function);
};
}
