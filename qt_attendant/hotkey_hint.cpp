/**
 * @file hotkey_hint.cpp
 * @brief Hotkey hint operations.
 */
#include "hotkey_hint.h"

namespace attendant {
QString hotkeyHint(const QKeySequence &sequence) {
    if (sequence.isEmpty())
        return {};
    QString arrow;
    switch (sequence[0].key()) {
    case Qt::Key_Left:
        arrow = QStringLiteral("←");
        break;
    case Qt::Key_Right:
        arrow = QStringLiteral("→");
        break;
    case Qt::Key_Up:
        arrow = QStringLiteral("↑");
        break;
    case Qt::Key_Down:
        arrow = QStringLiteral("↓");
        break;
    default:
        return sequence.toString(QKeySequence::NativeText);
    }
    auto prefix = QKeySequence(QKeyCombination(sequence[0].keyboardModifiers(), Qt::Key_A))
                      .toString(QKeySequence::NativeText);
    prefix.chop(1);
    return prefix + arrow;
}
} // namespace attendant

namespace attendant {
HotkeyLabel hotkeyLabel(const QString &label, const QString &hint) {
    if (hint.isEmpty())
        return {label, 0, 0};
    const QString key =
        hint.endsWith('+') ? QStringLiteral("+") : hint.mid(hint.lastIndexOf('+') + 1);
    auto normalized = label;
    normalized.replace(QChar(0x2212), QLatin1Char('-'));
    auto normalizedKey = key;
    normalizedKey.replace(QChar(0x2212), QLatin1Char('-'));
    const int position = normalized.indexOf(normalizedKey, 0, Qt::CaseInsensitive);
    if (position >= 0)
        return {label, position, int(key.size())};
    return {label + " " + hint, int(label.size()) + 1, int(hint.size())};
}
} // namespace attendant
