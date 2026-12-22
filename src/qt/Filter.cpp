/**
 * @file Filter.cpp
 * @brief Proxy model filtering rows by query, group and access level.
 */
#include "Filter.h"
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
void Filter::refilter() {
    beginFilterChange();
    endFilterChange();
}
} // namespace rnet::qt

namespace rnet::qt {
bool Filter::filterAcceptsRow(int row, const QModelIndex &) const {
    auto *m = static_cast<TableModel *>(sourceModel());
    const auto &r = m->rows.at(std::size_t(row));
    return (r.requiredAccess < 0 || access_allows(unsigned(r.requiredAccess), access)) &&
           (group.isEmpty() || r.group == group || r.group.startsWith(group + '~')) &&
           (query.isEmpty() || (r.id + ' ' + r.name + ' ' + r.value + ' ' + r.module +
                                [&r] {
                                    QString values;
                                    for (const auto &cell : r.cells)
                                        values += ' ' + cell.value;
                                    return values;
                                }())
                                   .contains(query, Qt::CaseInsensitive));
}
} // namespace rnet::qt
