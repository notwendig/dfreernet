/**
 * @file CapturePlayback.h
 * @brief Offline playback state for a recorded can session.
 */
#pragma once
#include <QString>
#include <QVariantList>

namespace attendant {
/**
 * @brief Offline playback state for a recorded CAN session.
 */
struct CapturePlayback {
    /**
     * @brief Events retained by this instance.
     */
    QVariantList events;
    /**
     * @brief Duration retained by this instance.
     */
    double duration = 0;
    /**
     * @brief Frames retained by this instance.
     */
    int frames = 0;
    /**
     * @brief Error retained by this instance.
     */
    QString error;
};
} // namespace attendant
