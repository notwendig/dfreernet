/**
 * @file Filter.h
 * @brief Proxy model filtering rows by query, group and access level.
 */
#pragma once
#include "../pe_image.h"
#include "../values.h"
#include "app_settings.h"
#include "icons.h"
#include "rnet_clock.h"
#include "rnet_distance.h"
#include <QAbstractTableModel>
#include <QElapsedTimer>
#include <QMainWindow>
#include <QPointer>
#include <QProcess>
#include <QSortFilterProxyModel>
#include <QStringList>
#include <functional>
#include <memory>

class QTreeWidget;
class QTreeWidgetItem;
class QTableView;
class QLineEdit;
class QPlainTextEdit;
class QDialog;
class QDockWidget;
class QListWidget;
class QComboBox;
class QLabel;
class QPushButton;
class QAction;
class QScreen;
class QMenu;
class QSocketNotifier;
class QTimer;
class QSplitter;
struct can_frame;

namespace rnet::qt {
class CanFrameTable;

class CanViewControls;

class CanHeartbeatIndicator;

class SleepInhibitor;

class HazardBlinkCycle;

/**
 * @brief Proxy model filtering rows by query, group and access level.
 */
class Filter final : public QSortFilterProxyModel {
  public:
    /**
     * @brief Query retained by this instance.
     */
    QString query, group /**< @brief Group value or retained state. */;
    /**
     * @brief Access retained by this instance.
     */
    AccessLevel access = AccessLevel::Dealer;
    using QSortFilterProxyModel::QSortFilterProxyModel;
    /**
     * @brief Performs refilter for filter.
     */
    void refilter();

  protected:
    /**
     * @brief Returns the filter accepts row value.
     * @param row Zero-based model row.
     * @param index Parent or item model index; an invalid parent denotes the model root.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool filterAcceptsRow(int row, const QModelIndex &index) const override;
};
} // namespace rnet::qt
