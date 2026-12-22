/**
 * @file TableModel.cpp
 * @brief Qt table model exposing stored values and profile columns.
 */
#include "TableModel.h"
#include "../catalog/ParameterCatalog.h"
#include "../catalog/ParameterDefinition.h"
#include "../catalog/PredefinedEditor.h"
#include "../catalog/StorageGroup.h"
#include "../catalog/StorageItem.h"
#include "../catalog/StorageMap.h"
#include "../catalog/StorageSection.h"
#include "../document/DocumentValue.h"
#include "../document/ParameterChoice.h"
#include "../document/RepositoryFile.h"
#include "../document/RepositoryLayout.h"
#include "../document/RepositorySection.h"
#include "../document/RnetDocument.h"
#include "../pe/Import.h"
#include "../pe/MenuItem.h"
#include "../pe/PeImage.h"
#include "../pe/Resource.h"
#include "../pe/Section.h"
#include "../pe/TextResource.h"
#include "AppSettings.h"
#include "CanSendQueue.h"
#include "RnetClockValue.h"
#include "RnetDistanceValue.h"
#include "internal/window/functions.h"
#include "window.h"

namespace rnet::qt {
int TableModel::rowCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : int(rows.size());
}

int TableModel::columnCount(const QModelIndex &parent) const {
    return parent.isValid() ? 0 : headings.size();
}

Qt::ItemFlags TableModel::flags(const QModelIndex &index) const {
    auto result = QAbstractTableModel::flags(index);
    int valueIndex = -1;
    if (index.isValid() && index.row() < int(rows.size())) {
        const auto &row = rows.at(index.row());
        if (profileLayout && index.column() >= 2 && index.column() < headings.size() - 1)
            valueIndex = row.cells.at(std::size_t(index.column() - 2)).valueIndex;
        else if (!profileLayout && index.column() == 2)
            valueIndex = row.valueIndex;
    }
    if (canEdit && canEdit(valueIndex))
        result |= Qt::ItemIsEditable;
    return result;
}
} // namespace rnet::qt

namespace rnet::qt {
QVariant TableModel::data(const QModelIndex &i, int role) const {
    if (!i.isValid() || i.row() >= int(rows.size()))
        return {};
    const auto &r = rows[std::size_t(i.row())];
    if (profileLayout) {
        const bool valueColumn = i.column() >= 2 && i.column() < headings.size() - 1;
        const auto *cell = valueColumn ? &r.cells.at(std::size_t(i.column() - 2)) : nullptr;
        if (role == Qt::UserRole)
            return cell ? cell->valueIndex : -1;
        if (role == Qt::DecorationRole && i.column() == 1 && r.icon != Icon::None)
            return uiIcon(r.icon);
        if (r.unread && i.column() != headings.size() - 1 && role == Qt::ForegroundRole)
            return QColor(Qt::gray);
        if (i.column() == headings.size() - 1 && r.requiredAccess >= 0 && r.requiredAccess <= 3) {
            if (role == Qt::BackgroundRole)
                return accessColor(r.requiredAccess);
            if (role == Qt::ForegroundRole)
                return QColor(r.requiredAccess >= 2 ? Qt::white : Qt::black);
        }
        if (cell && cell->changed) {
            if (role == Qt::ForegroundRole)
                return QColor(Qt::red);
            if (role == Qt::FontRole) {
                QFont font;
                font.setBold(true);
                return font;
            }
        }
        if (role == Qt::ToolTipRole)
            return cell && !cell->detail.isEmpty() ? cell->detail : r.detail;
        if (role != Qt::DisplayRole)
            return {};
        if (i.column() == 0)
            return r.id;
        if (i.column() == 1)
            return r.name;
        if (cell)
            return cell->value;
        if (i.column() == headings.size() - 1 && r.requiredAccess >= 0)
            return QString::number(r.requiredAccess) + " · " +
                   QCoreApplication::translate("RNet",
                                               access_level_name(AccessLevel(r.requiredAccess)));
        return {};
    }
    if (role == Qt::UserRole)
        return r.valueIndex;
    if (role == Qt::DecorationRole && i.column() == 1 && r.icon != Icon::None)
        return uiIcon(r.icon);
    if (r.unread && i.column() != headings.size() - 1 && role == Qt::ForegroundRole)
        return QColor(Qt::gray);
    if (i.column() == headings.size() - 1 && r.requiredAccess >= 0 && r.requiredAccess <= 3) {
        if (role == Qt::BackgroundRole)
            return accessColor(r.requiredAccess);
        if (role == Qt::ForegroundRole)
            return QColor(r.requiredAccess >= 2 ? Qt::white : Qt::black);
    }
    if (i.column() == 2 && r.changed) {
        if (role == Qt::ForegroundRole)
            return QColor(Qt::red);
        if (role == Qt::FontRole) {
            QFont font;
            font.setBold(true);
            return font;
        }
    }
    if (role == Qt::ToolTipRole) {
        if ((headings.size() == 6 || headings.size() == 7) && i.column() == 3)
            return QCoreApplication::translate("RNet", "Unit: %1\nScale: %2\nRaw min: %3\nRaw max: "
                                                       "%4\nCatalog metadata; no unit conversion.")
                .arg(r.unit, r.scale, r.minimum, r.maximum);
        if (headings.size() == 7 && i.column() == 5)
            return r.module;
        return r.detail;
    }
    if (role != Qt::DisplayRole)
        return {};
    if (i.column() == headings.size() - 1 && r.requiredAccess >= 0)
        return QString::number(r.requiredAccess) + " · " +
               QCoreApplication::translate("RNet",
                                           access_level_name(AccessLevel(r.requiredAccess)));
    switch (i.column()) {
    case 0:
        return r.id;
    case 1:
        return r.name;
    case 2:
        return r.value;
    case 3:
        if (headings.size() == 6 || headings.size() == 7)
            return r.metadataSummary;
        return r.location;
    case 4:
        if (headings.size() == 6 || headings.size() == 7)
            return r.location;
        break;
    case 5:
        if (headings.size() == 7)
            return r.module;
        break;
    }
    return {};
}
} // namespace rnet::qt

namespace rnet::qt {
QVariant TableModel::headerData(int i, Qt::Orientation o, int role) const {
    if (role != Qt::DisplayRole || o != Qt::Horizontal || i < 0 || i >= headings.size())
        return {};
    QString title = headings[i];
    if (title == QCoreApplication::translate("RNet", "Unit · Scale · Min–Max"))
        title.replace(QStringLiteral(" · Min"), QStringLiteral("\nMin"));
    else if (title == QCoreApplication::translate("RNet", "Stored raw value")) {
        const int breakAt = title.lastIndexOf(' ');
        if (breakAt >= 0)
            title.replace(breakAt, 1, QStringLiteral("\n"));
    } else if (title == QCoreApplication::translate("RNet", "Profile / element") ||
               title == QCoreApplication::translate("RNet", "Module / group"))
        title.replace(QStringLiteral(" / "), QStringLiteral(" /\n"));
    return title;
}
} // namespace rnet::qt

namespace rnet::qt {
void TableModel::replace(std::vector<Row> r, QStringList h, bool profiles) {
    beginResetModel();
    rows = std::move(r);
    headings = std::move(h);
    profileLayout = profiles;
    endResetModel();
}
} // namespace rnet::qt
