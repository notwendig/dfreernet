/**
 * @file CanViewControls.cpp
 * @brief Controls for following can traffic and selecting count or frequency display.
 */
#include "CanViewControls.h"
#include "internal/can_frame_table/functions.h"

namespace rnet::qt {
CanViewControls::CanViewControls(QWidget *parent, const char *name, const QString &settingsPrefix,
                                 bool defaultFollow, std::function<void()> changed)
    : QWidget(parent) {
    setObjectName(name);
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(3);
    const auto prefix = QString::fromLatin1(name);
    auto button = [&](const QString &suffix, Icon icon) {
        auto *result = new QToolButton(this);
        result->setObjectName(prefix + suffix);
        result->setCheckable(true);
        result->setAutoRaise(true);
        result->setIcon(uiIcon(icon));
        result->setIconSize(QSize(20, 20));
        result->setFixedSize(32, 30);
        result->setToolButtonStyle(Qt::ToolButtonIconOnly);
        result->setStyleSheet("QToolButton:checked { background: palette(midlight); "
                              "border: 1px solid palette(mid); border-radius: 4px; }");
        layout->addWidget(result);
        return result;
    };
    follow_ = button("Follow", Icon::Monitor);
    count_ = button("Count", Icon::Number);
    layout->addSpacing(8);
    hertz_ = button("Hz", Icon::Signal);
    milliseconds_ = button("Ms", Icon::Clock);
    layout->addStretch();
    auto *viewGroup = new QButtonGroup(this);
    viewGroup->addButton(follow_);
    viewGroup->addButton(count_);
    auto *unitGroup = new QButtonGroup(this);
    unitGroup->addButton(hertz_);
    unitGroup->addButton(milliseconds_);
    const QSettings settings;
    const int defaultMode = defaultFollow ? 0 : 1;
    (settings.value(settingsPrefix + "Mode", defaultMode).toInt() == 0 ? follow_ : count_)
        ->setChecked(true);
    (settings.value(settingsPrefix + "Unit", 0).toInt() == 1 ? milliseconds_ : hertz_)
        ->setChecked(true);
    connect(follow_, &QToolButton::clicked, this, [settingsPrefix, changed] {
        QSettings().setValue(settingsPrefix + "Mode", 0);
        changed();
    });
    connect(count_, &QToolButton::clicked, this, [settingsPrefix, changed] {
        QSettings().setValue(settingsPrefix + "Mode", 1);
        changed();
    });
    connect(hertz_, &QToolButton::clicked, this, [settingsPrefix, changed] {
        QSettings().setValue(settingsPrefix + "Unit", 0);
        changed();
    });
    connect(milliseconds_, &QToolButton::clicked, this, [settingsPrefix, changed] {
        QSettings().setValue(settingsPrefix + "Unit", 1);
        changed();
    });
    retranslate();
}
} // namespace rnet::qt

namespace rnet::qt {
bool CanViewControls::follow() const {
    return follow_->isChecked();
}
} // namespace rnet::qt

namespace rnet::qt {
CanFrameTable::AverageUnit CanViewControls::averageUnit() const {
    return hertz_->isChecked() ? CanFrameTable::AverageUnit::Hertz
                               : CanFrameTable::AverageUnit::Milliseconds;
}
} // namespace rnet::qt

namespace rnet::qt {
void CanViewControls::retranslate() {
    auto label = [](QToolButton *button, const char *source) {
        const auto translated = QCoreApplication::translate("RNet", source);
        button->setToolTip(translated);
        button->setAccessibleName(translated);
    };
    label(follow_, "Follow");
    label(count_, "Count");
    label(hertz_, "Average rate (Hz)");
    label(milliseconds_, "Average interval (ms)");
}
} // namespace rnet::qt
