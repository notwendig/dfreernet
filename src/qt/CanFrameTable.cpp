/**
 * @file CanFrameTable.cpp
 * @brief Can traffic table retaining counts, payloads, sorting and column layout.
 */
#include "CanFrameTable.h"
#include "internal/can_frame_table/functions.h"

namespace rnet::qt {
CanFrameTable::CanFrameTable(QWidget *parent, const char *name, const QFont &font)
    : QTableWidget(parent) {
    setObjectName(name);
    setColumnCount(4);
    retranslate();
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setSelectionMode(QAbstractItemView::NoSelection);
    setFocusPolicy(Qt::NoFocus);
    verticalHeader()->hide();
    horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    horizontalHeader()->setSectionsClickable(true);
    horizontalHeader()->setSectionsMovable(true);
    horizontalHeader()->setSortIndicatorShown(true);
    horizontalHeader()->setStretchLastSection(false);
    setColumnWidth(0, 105);
    setColumnWidth(1, 115);
    setColumnWidth(2, 90);
    setColumnWidth(3, 280);
    setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    setFont(font);
    layoutKey_ = QStringLiteral("ui/columns/v1/") + QString::fromLatin1(name);
    sortKey_ = QStringLiteral("ui/canSort/v1/") + QString::fromLatin1(name);
    const auto layout = QSettings().value(layoutKey_).toByteArray();
    if (!layout.isEmpty())
        horizontalHeader()->restoreState(layout);
    const auto savedSort = QSettings().value(sortKey_).toList();
    const int sortColumn =
        savedSort.size() == 2 && savedSort[0].toInt() >= 0 && savedSort[0].toInt() < columnCount()
            ? savedSort[0].toInt()
            : 1;
    const auto sortOrder = savedSort.size() == 2 && savedSort[1].toInt() == int(Qt::DescendingOrder)
                               ? Qt::DescendingOrder
                               : Qt::AscendingOrder;
    setSortingEnabled(true);
    sortItems(sortColumn, sortOrder);
    layoutSaveTimer_ = new QTimer(this);
    layoutSaveTimer_->setSingleShot(true);
    layoutSaveTimer_->setInterval(250);
    connect(layoutSaveTimer_, &QTimer::timeout, this, [this] { saveLayout(); });
    auto changed = [this] {
        layoutDirty_ = true;
        layoutSaveTimer_->start();
    };
    connect(horizontalHeader(), &QHeaderView::sectionResized, this,
            [changed](int, int, int) { changed(); });
    connect(horizontalHeader(), &QHeaderView::sectionMoved, this,
            [changed](int, int, int) { changed(); });
    connect(horizontalHeader(), &QHeaderView::sortIndicatorChanged, this,
            [changed](int, Qt::SortOrder) { changed(); });
    elapsed_.start();
    auto *timer = new QTimer(this);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this] { updateAverages(); });
    timer->start();
}
} // namespace rnet::qt

namespace rnet::qt {
CanFrameTable::~CanFrameTable() {
    saveLayout();
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::saveLayout() {
    if (!layoutDirty_)
        return;
    QSettings settings;
    settings.setValue(layoutKey_, horizontalHeader()->saveState());
    settings.setValue(sortKey_, QVariantList{horizontalHeader()->sortIndicatorSection(),
                                             int(horizontalHeader()->sortIndicatorOrder())});
    settings.sync();
    if (settings.status() == QSettings::NoError)
        layoutDirty_ = false;
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::retranslate() {
    setHorizontalHeaderLabels({QCoreApplication::translate("RNet", "Count"),
                               QStringLiteral("CAN ID"),
                               averageUnit_ == AverageUnit::Hertz ? QStringLiteral("avg [Hz]")
                                                                  : QStringLiteral("avg [ms]"),
                               QCoreApplication::translate("RNet", "Latest payload")});
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::setAverageUnit(AverageUnit unit) {
    if (averageUnit_ == unit)
        return;
    averageUnit_ = unit;
    retranslate();
    updateAverages();
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::observe(const QString &id, unsigned dlc, const QString &payload) {
    auto &count = counts_[id];
    ++count.frames;
    count.dlc = dlc;
    count.payload = payload;
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::resetCounts() {
    counts_.clear();
    setRowCount(0);
    elapsed_.restart();
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::refresh() {
    const int sortColumn = horizontalHeader()->sortIndicatorSection();
    const auto sortOrder = horizontalHeader()->sortIndicatorOrder();
    setSortingEnabled(false);
    setRowCount(int(counts_.size()));
    int row = 0;
    for (const auto &[id, count] : counts_) {
        auto setCell = [this, row](int column, const QString &value, SortItem::Kind kind,
                                   const QVariant &sortValue = {}, bool right = false) {
            auto *item = this->item(row, column);
            if (!item) {
                item = new SortItem(kind);
                setItem(row, column, item);
            }
            item->setText(value);
            if (sortValue.isValid())
                item->setData(Qt::UserRole, sortValue);
            if (right)
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        };
        setCell(0, QString::number(count.frames).rightJustified(8, ' '), SortItem::Kind::Integer,
                count.frames, true);
        setCell(1, id, SortItem::Kind::Integer, id.section(' ', 0, 0).toULongLong(nullptr, 16),
                true);
        setCell(3, QStringLiteral("[%1] %2").arg(count.dlc).arg(count.payload),
                SortItem::Kind::Text);
        ++row;
    }
    updateAverages();
    setSortingEnabled(true);
    sortItems(sortColumn, sortOrder);
}
} // namespace rnet::qt

namespace rnet::qt {
void CanFrameTable::updateAverages() {
    if (!isVisible())
        return;
    const bool sorting = isSortingEnabled();
    const int sortColumn = horizontalHeader()->sortIndicatorSection();
    const auto sortOrder = horizontalHeader()->sortIndicatorOrder();
    if (sorting)
        setSortingEnabled(false);
    const double seconds = qMax(1.0, elapsed_.elapsed() / 1000.0);
    for (int row = 0; row < rowCount(); ++row) {
        const auto idItem = this->item(row, 1);
        if (!idItem)
            continue;
        const auto found = counts_.find(idItem->text());
        if (found == counts_.end())
            continue;
        const auto &count = found->second;
        auto *item = this->item(row, 2);
        if (!item) {
            item = new SortItem(SortItem::Kind::Rate);
            setItem(row, 2, item);
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        }
        const double value = averageUnit_ == AverageUnit::Hertz ? count.frames / seconds
                                                                : seconds * 1000.0 / count.frames;
        item->setText(QString::number(value, 'f', 2));
        item->setData(Qt::UserRole, value);
    }
    if (sorting) {
        setSortingEnabled(true);
        sortItems(sortColumn, sortOrder);
    }
}
} // namespace rnet::qt
