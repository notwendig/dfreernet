/**
 * @file CjsmSoftkey.cpp
 * @brief Short-press and hold-button gesture mapped to configured controller functions.
 */
#include "CjsmSoftkey.h"
#include <QEvent>
#include <QPainter>
#include <QPainterPath>

namespace attendant {
namespace {
/**
 * @brief Performs symbol for the current operation.
 * @param p P supplied by the caller.
 * @param code Protocol code or raw value.
 * @param rect Rect supplied by the caller.
 */
void symbol(QPainter &p, int code, QRectF rect) {
    p.save();
    p.translate(rect.center());
    p.scale(rect.width() / 32, rect.height() / 32);
    p.setPen(QPen(p.pen().color(), 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);
    if (code == 60 || code == 61) {
        if (code == 61)
            p.scale(-1, 1);
        QPainterPath path;
        path.moveTo(-13, 0);
        path.lineTo(-3, -9);
        path.lineTo(-3, -4);
        path.lineTo(12, -4);
        path.lineTo(12, 4);
        path.lineTo(-3, 4);
        path.lineTo(-3, 9);
        path.closeSubpath();
        p.drawPath(path);
    } else if (code == 62) {
        p.drawPolygon(QPolygonF({{-13, 11}, {0, -12}, {13, 11}}));
        p.drawLine(0, -4, 0, 3);
        p.drawPoint(0, 7);
    } else if (code == 59) {
        p.drawArc(QRectF(-10, -10, 14, 20), -90 * 16, 180 * 16);
        p.drawLine(-3, -10, -3, 10);
        for (int y : {-8, 0, 8})
            p.drawLine(4, y, 13, y + 2);
    } else if (code == 64) {
        p.drawEllipse(QPointF(), 7, 7);
        p.drawEllipse(QPointF(), 2, 2);
        for (int n = 0; n < 8; ++n) {
            p.rotate(45);
            p.drawLine(0, -9, 0, -12);
        }
    } else if (code == 21 || code == 22) {
        p.drawEllipse(QPointF(), 12, 12);
        p.drawLine(-6, 0, 6, 0);
        if (code == 21)
            p.drawLine(0, -6, 0, 6);
    } else if (code == 11 || code == 12) {
        if (code == 12)
            p.scale(-1, 1);
        p.drawLine(-11, 0, 11, 0);
        p.drawLine(4, -7, 11, 0);
        p.drawLine(4, 7, 11, 0);
    } else {
        p.setFont(QFont(p.font().family(), code >= 13 && code <= 20 ? 11 : 9, QFont::Bold));
        p.drawText(QRectF(-18, -14, 36, 28), Qt::AlignCenter,
                   code == 255                ? QStringLiteral("—")
                   : code >= 13 && code <= 20 ? QString("M%1").arg(code - 12)
                                              : QString::number(code));
    }
    p.restore();
}
} // namespace

CjsmSoftkey::CjsmSoftkey(QWidget *parent) : QPushButton(parent) {
    setMinimumSize(54, 54);
    setMaximumSize(66, 64);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    setAutoRepeat(false);
    hold_.setSingleShot(true);
    connect(this, &QPushButton::pressed, this, [this] {
        armed_ = true;
        timed_ = false;
        if (second_ != 255 && second_ != first_)
            hold_.start(delay_);
    });
    connect(&hold_, &QTimer::timeout, this, [this] {
        if (!armed_ || !isDown() || !isEnabled())
            return;
        timed_ = true;
        emit functionRequested(second_);
        update();
    });
    connect(this, &QPushButton::released, this, [this] {
        const bool shortPress = armed_ && !timed_;
        cancelGesture();
        if (shortPress && first_ != 255)
            emit functionRequested(first_);
    });
}

void CjsmSoftkey::configure(int first, int second, int holdMs, const QString &firstName,
                            const QString &secondName, bool right) {
    if (first_ != first || second_ != second || delay_ != holdMs)
        cancelGesture();
    first_ = first;
    second_ = second;
    delay_ = holdMs;
    right_ = right;
    setAccessibleName(firstName + (second == 255 ? QString() : QString(" / ") + secondName));
    update();
}

void CjsmSoftkey::beginKeyPress() {
    if (!isEnabled() || armed_ || isDown())
        return;
    setDown(true);
    emit pressed();
}

void CjsmSoftkey::endKeyPress() {
    if (!armed_)
        return;
    setDown(false);
    emit released();
}

void CjsmSoftkey::cancelGesture() {
    hold_.stop();
    armed_ = timed_ = false;
    setDown(false);
    update();
}

bool CjsmSoftkey::event(QEvent *event) {
    if (event->type() == QEvent::Hide || event->type() == QEvent::WindowDeactivate ||
        event->type() == QEvent::FocusOut ||
        (event->type() == QEvent::EnabledChange && !isEnabled()))
        cancelGesture();
    return QPushButton::event(event);
}

void CjsmSoftkey::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(hasFocus() ? QColor("#a9ddff") : QColor("#3b8eb8"), hasFocus() ? 2 : 1));
    p.setBrush(isDown() ? QColor("#275571") : QColor("#152b3b"));
    p.drawRoundedRect(rect().adjusted(2, 2, -2, -2), 9, 9);
    const int edge = right_ ? width() - 8 : 4;
    p.fillRect(QRect(edge, 14, 4, height() - 28),
               isEnabled() ? QColor("#35b4ec") : QColor("#435567"));
    const bool paired = second_ != 255 && second_ != first_;
    const qreal icon = 22, small = 14, gap = 6;
    QFont keyFont = font();
    keyFont.setPixelSize(9);
    keyFont.setBold(true);
    const qreal left = (width() - icon) / 2;
    const qreal top =
        (height() - (hint_.isEmpty() ? 0 : 16) - (paired ? icon + gap + small : icon)) / 2;
    const auto first = QRectF(left, top, icon, icon);
    const auto second = QRectF(left + (icon - small) / 2, top + icon + gap, small, small);
    p.setPen(isEnabled() ? QColor("#f5faff") : QColor("#7c8b9b"));
    symbol(p, first_, first);
    if (second_ != 255 && second_ != first_) {
        p.setPen(timed_ ? QColor("#ffdf6f") : QColor("#96b3c7"));
        symbol(p, second_, second);
    }
    if (!hint_.isEmpty()) {
        p.setFont(keyFont);
        p.setPen(QColor("#88cbea"));
        p.drawText(rect().adjusted(7, height() - 19, -7, -5), Qt::AlignCenter,
                   p.fontMetrics().elidedText(hint_, Qt::ElideRight, width() - 14));
    }
}
} // namespace attendant

namespace attendant {
void CjsmSoftkey::setHotkeyHint(const QString &hint) {
    if (hint_ != hint) {
        hint_ = hint;
        setAccessibleDescription(hint);
        update();
    }
}
} // namespace attendant
