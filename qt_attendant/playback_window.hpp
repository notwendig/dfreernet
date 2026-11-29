#pragma once
#include "capture_playback.hpp"
#include <QWidget>
#include <QElapsedTimer>
#include <QTimer>
#include <memory>
namespace Ui {class PlaybackWindow;}
namespace attendant {
class PlaybackWindow final : public QWidget {
    Q_OBJECT
public:
    explicit PlaybackWindow(const CapturePlayback &capture,QWidget *parent=nullptr);
    ~PlaybackWindow() override;
    double position() const {return position_;}
    QVariantMap current() const;
    void seek(double seconds);
    void togglePlaying();
    void jump(int direction);
protected:
    void changeEvent(QEvent *event) override;
private:
    std::unique_ptr<Ui::PlaybackWindow> ui_;
    CapturePlayback capture_;
    QTimer timer_;
    QElapsedTimer elapsed_;
    double position_=0,rate_=1;
    int index_=-1;
    void refresh();
};
}
