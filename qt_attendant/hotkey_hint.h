/**
 * @file hotkey_hint.h
 * @brief Hotkey hint operations.
 */
#pragma once

namespace attendant {
struct HotkeyLabel;
}

#include "HotkeyLabel.h"
#include <QKeySequence>

namespace attendant {
/**
 * @brief Returns the hotkey hint value.
 * @param sequence Keyboard shortcut or monotonic message sequence.
 * @return The hotkey hint result.
 */
QString hotkeyHint(const QKeySequence &sequence);

/**
 * @brief Returns the hotkey label value.
 * @param label User-visible label.
 * @param hint Hint supplied by the caller.
 * @return The hotkey label result.
 */
HotkeyLabel hotkeyLabel(const QString &label, const QString &hint);

} // namespace attendant
