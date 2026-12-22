/**
 * @file PlaybackWindow.h
 * @brief Offline can playback window with traffic and seat visualization.
 */
#pragma once
#include "CapturePlayback.h"
#include "capture_playback.h"
#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>
#include <memory>

namespace Ui {
class PlaybackWindow;
}

namespace attendant {
/**
 * @brief Offline CAN playback window with traffic and seat visualization.
 */
class PlaybackWindow final : public QWidget {
    Q_OBJECT
  public:
    /**
     * @brief Constructs offline can playback window with traffic and seat visualization.
     * @param capture Capture supplied by the caller.
     * @param parent Optional Qt owner; when non-null, it controls this object’s lifetime.
     */
    explicit PlaybackWindow(const CapturePlayback &capture, QWidget *parent = nullptr);
    /**
     * @brief Releases the resources owned by this playback window instance.
     */
    ~PlaybackWindow() override;
    /**
     * @brief Returns position for this playback window.
     * @return The position result.
     */
    double position() const;
    /**
     * @brief Returns current for this playback window.
     * @return The current result.
     */
    QVariantMap current() const;
    /**
     * @brief Performs seek for playback window.
     * @param seconds Seconds supplied by the caller.
     */
    void seek(double seconds);
    /**
     * @brief Toggles playing.
     */
    void togglePlaying();
    /**
     * @brief Performs jump for playback window.
     * @param direction Direction supplied by the caller.
     */
    void jump(int direction);

  protected:
    /**
     * @brief Performs change event for playback window.
     * @param event Borrowed Qt event, valid for this callback only.
     */
    void changeEvent(QEvent *event) override;

  private:
    /**
     * @brief Ui retained by this instance.
     */
    std::unique_ptr<Ui::PlaybackWindow> ui_;
    /**
     * @brief Capture retained by this instance.
     */
    CapturePlayback capture_;
    /**
     * @brief Timer retained by this instance.
     */
    QTimer timer_;
    /**
     * @brief Elapsed retained by this instance.
     */
    QElapsedTimer elapsed_;
    /**
     * @brief Position retained by this instance.
     */
    double position_ = 0, rate_ /**< @brief Rate value or retained state. */ = 1;
    /**
     * @brief Index retained by this instance.
     */
    int index_ = -1;
    /**
     * @brief Refreshes playback window.
     */
    void refresh();
};
} // namespace attendant
