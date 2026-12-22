/**
 * @file TableModel.h
 * @brief Qt table model exposing stored values and profile columns.
 */
#pragma once
#include "../pe_image.h"
#include "../values.h"
#include "Row.h"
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
#include <vector>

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
 * @brief Qt table model exposing stored values and profile columns.
 */
class TableModel final : public QAbstractTableModel {
  public:
    /**
     * @brief Rows retained by this instance.
     */
    std::vector<Row> rows;
    /**
     * @brief Profile layout retained by this instance.
     */
    bool profileLayout = false;
    /**
     * @brief Headings retained by this instance.
     */
    QStringList headings{"Parameter ID", "Parameter", "Stored raw value", "Profile / element"};
    using QAbstractTableModel::QAbstractTableModel;
    /**
     * @brief Returns the row count value.
     * @param parent Parent or item model index; an invalid parent denotes the model root.
     * @return The row count result.
     */
    int rowCount(const QModelIndex &parent = {}) const override;
    /**
     * @brief Returns the column count value.
     * @param parent Parent or item model index; an invalid parent denotes the model root.
     * @return The column count result.
     */
    int columnCount(const QModelIndex &parent = {}) const override;
    /**
     * @brief Returns data for this table model.
     * @param i Parent or item model index; an invalid parent denotes the model root.
     * @param role Qt data role requested by the caller.
     * @return The data result.
     */
    QVariant data(const QModelIndex &i, int role = Qt::DisplayRole) const override;
    /**
     * @brief Returns header data for this table model.
     * @param i I supplied by the caller.
     * @param o O supplied by the caller.
     * @param role Qt data role requested by the caller.
     * @return The header data result.
     */
    QVariant headerData(int i, Qt::Orientation o, int role = Qt::DisplayRole) const override;
    /**
     * @brief Can edit retained by this instance.
     */
    std::function<bool(int)> canEdit;
    /**
     * @brief Returns flags for this table model.
     * @param index Parent or item model index; an invalid parent denotes the model root.
     * @return The flags result.
     */
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    /**
     * @brief Performs replace for table model.
     * @param r R supplied by the caller.
     * @param h H supplied by the caller.
     * @param profiles Profiles supplied by the caller.
     */
    void replace(std::vector<Row> r, QStringList h, bool profiles = false);
};
} // namespace rnet::qt
