/**
 * @file capture_playback.h
 * @brief Capture playback operations.
 */
#pragma once

namespace attendant {
struct CapturePlayback;
}

#include "CapturePlayback.h"
#include <QString>
#include <QVariantList>

namespace attendant {

/**
 * @brief Reads capture.
 * @param path Input or destination filesystem path.
 * @return The read capture result.
 */
CapturePlayback readCapture(const QString &path);
} // namespace attendant
