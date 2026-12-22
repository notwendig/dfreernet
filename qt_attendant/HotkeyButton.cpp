/**
 * @file HotkeyButton.cpp
 * @brief Push button displaying an accessible keyboard shortcut hint.
 */
#include "HotkeyButton.h"
#include "HotkeyLabel.h"
#include "hotkey_hint.h"
#include <QCoreApplication>
#include <QHelpEvent>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTextCharFormat>
#include <QTextLayout>
#include <QToolTip>

namespace attendant {
bool HotkeyButton::event(QEvent *event) {
    if (event->type() == QEvent::ToolTip && !hint_.isEmpty()) {
        auto *help = static_cast<QHelpEvent *>(event);
        QString description = toolTip();
        if (description.startsWith("<qt>") && description.endsWith("</qt>"))
            description = description.mid(4, description.size() - 9);
        else
            description = description.toHtmlEscaped().replace("\n", "<br>");
        if (!description.isEmpty())
            description += "<br>";
        description += QCoreApplication::translate("RNet", "Hotkey: %1").arg(hint_).toHtmlEscaped();
        QToolTip::showText(help->globalPos(), "<qt>" + description + "</qt>", this);
        return true;
    }
    return QPushButton::event(event);
}

void HotkeyButton::paintEvent(QPaintEvent *event) {
    if (hint_.isEmpty()) {
        QPushButton::paintEvent(event);
        return;
    }
    QStylePainter painter(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    option.text.clear();
    painter.drawControl(QStyle::CE_PushButton, option);
    auto area = rect().adjusted(4, 2, -4, -2);
    if (isDown())
        area.translate(style()->pixelMetric(QStyle::PM_ButtonShiftHorizontal),
                       style()->pixelMetric(QStyle::PM_ButtonShiftVertical));
    painter.setPen(option.palette.color(isEnabled() ? QPalette::Active : QPalette::Disabled,
                                        QPalette::ButtonText));
    const auto label = hotkeyLabel(text(), hint_);
    QFont font = this->font();
    QTextLayout layout(label.text, font);
    QTextCharFormat underlined;
    underlined.setFontUnderline(label.text == text());
    underlined.setForeground(QColor("#88cbea"));
    underlined.setFontWeight(QFont::Bold);
    QTextLayout::FormatRange range;
    range.start = label.underlineStart;
    range.length = label.underlineLength;
    range.format = underlined;
    layout.setFormats({range});
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::NoWrap);
    layout.setTextOption(textOption);
    layout.beginLayout();
    auto line = layout.createLine();
    line.setLineWidth(area.width());
    layout.endLayout();
    // Fit captions within the compact controls without clipping their text.
    if (line.naturalTextWidth() > area.width()) {
        const qreal factor = area.width() / line.naturalTextWidth();
        painter.save();
        painter.translate(area.left(), area.center().y() - line.height() / 2);
        painter.scale(factor, 1);
        layout.draw(&painter, QPointF());
        painter.restore();
    } else
        layout.draw(&painter, QPointF(area.center().x() - line.naturalTextWidth() / 2,
                                      area.center().y() - line.height() / 2));
}
} // namespace attendant

namespace attendant {
HotkeyButton::HotkeyButton(QWidget *parent) : QPushButton(parent) {}

void HotkeyButton::setHotkeyHint(const QString &hint) {
    if (hint_ != hint) {
        hint_ = hint;
        setAccessibleDescription(hint);
        update();
    }
}
} // namespace attendant
