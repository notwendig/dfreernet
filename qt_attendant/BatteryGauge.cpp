/**
 * @file BatteryGauge.cpp
 * @brief Segmented battery widget with configurable low-battery flashing.
 */
#include "BatteryGauge.h"
#include <QCoreApplication>
#include <QEvent>
#include <QPainter>

namespace attendant {
namespace { /**
             * @brief Returns the text value.
             * @param value Value to read, display or apply.
             * @return The text result.
             */

QString text(const char *value) {
    return QCoreApplication::translate("RNet", value);
}
} // namespace

BatteryGauge::BatteryGauge(QWidget *parent) : QWidget(parent) {
    setMinimumSize(100, 10);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    updateDescription();
}

void BatteryGauge::setPercent(int value) {
    if (value < 0 || value > 100)
        value = -1;
    if (value == percent_)
        return;
    percent_ = value;
    updateDescription();
    update();
}

void BatteryGauge::updateDescription() {
    setAccessibleName(text("Battery"));
    const auto description =
        percent_ < 0 ? text("Waiting for battery data") : text("Battery: %1%").arg(percent_);
    setAccessibleDescription(description);
    setToolTip(description);
}

void BatteryGauge::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updateDescription();
        update();
    }
}

void BatteryGauge::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal top = (height() - 8) / 2.0;
    p.setPen(QPen(QColor("#65717c"), 1));
    p.setBrush(QColor("#101b27"));
    p.drawRect(QRectF(0.5, top + 0.5, width() - 1, 7));
    p.setPen(Qt::NoPen);
    const qreal step = (width() - 4) / 10.0;
    const int lit = percent_ < 0 ? 0 : (percent_ + 9) / 10;
    for (int segment = 0; segment < 10; ++segment) {
        const QRectF cell(2 + segment * step, top + 2, step - 1.5, 4);
        const QColor color = segment >= lit ? QColor("#72777b")
                                            : QColor(segment < 3   ? "#ed5858"
                                                     : segment < 7 ? "#efcf45"
                                                                   : "#49c875");
        p.fillRect(cell, color);
    }
}
} // namespace attendant

namespace attendant {
int BatteryGauge::percent() const {
    return percent_;
}

QSize BatteryGauge::sizeHint() const {
    return {138, 10};
}
} // namespace attendant
