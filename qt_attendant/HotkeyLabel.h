/**
 * @file HotkeyLabel.h
 * @brief Rendered label text and the range marking its shortcut character.
 */
#pragma once
#include <QKeySequence>

namespace attendant {
/**
 * @brief Rendered label text and the range marking its shortcut character.
 */
struct HotkeyLabel {
    /**
     * @brief Text retained by this instance.
     */
    QString text;
    /**
     * @brief Underline start retained by this instance.
     */
    int underlineStart = 0,
        underlineLength /**< @brief Underline length value or retained state. */ = 0;
};
} // namespace attendant
