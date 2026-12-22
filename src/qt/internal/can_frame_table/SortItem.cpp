/**
 * @file SortItem.cpp
 * @brief Table item retaining a typed sorting value independently of its display text.
 */
#include "SortItem.h"
#include "functions.h"

namespace rnet::qt::detail_can_frame_table {
SortItem::SortItem(Kind kind) : kind_(kind) {}

bool SortItem::operator<(const QTableWidgetItem &other) const {
    const auto *rhs = dynamic_cast<const SortItem *>(&other);
    if (rhs && rhs->kind_ == kind_) {
        if (kind_ == Kind::Integer) {
            const auto left = data(Qt::UserRole).toULongLong();
            const auto right = rhs->data(Qt::UserRole).toULongLong();
            if (left != right)
                return left < right;
        } else if (kind_ == Kind::Rate) {
            const auto left = data(Qt::UserRole).toDouble();
            const auto right = rhs->data(Qt::UserRole).toDouble();
            if (left != right)
                return left < right;
        }
    }
    return QTableWidgetItem::operator<(other);
}
} // namespace rnet::qt::detail_can_frame_table
