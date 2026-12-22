/**
 * @file Row.h
 * @brief View-model row for a parameter, repository record or catalog entry.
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
 * @brief View-model row for a parameter, repository record or catalog entry.
 */
struct Row {
    /**
     * @brief Id retained by this instance.
     */
    QString id, name /**< @brief Name value or retained state. */,
        value /**< @brief Value value or retained state. */,
        location /**< @brief Location value or retained state. */,
        group /**< @brief Group value or retained state. */,
        detail /**< @brief Detail value or retained state. */;
    /**
     * @brief Value index retained by this instance.
     */
    int valueIndex = -1;
    /**
     * @brief Required access retained by this instance.
     */
    int requiredAccess = -1;
    /**
     * @brief Changed retained by this instance.
     */
    bool changed = false;
    /**
     * @brief Icon retained by this instance.
     */
    Icon icon = Icon::None;
    /**
     * @brief Unread retained by this instance.
     */
    bool unread = false;

    /**
     * @brief Local aggregate holding cell.
     */
    struct Cell {
        /**
         * @brief Value retained by this instance.
         */
        QString value, detail /**< @brief Detail value or retained state. */;
        /**
         * @brief Value index retained by this instance.
         */
        int valueIndex = -1;
        /**
         * @brief Changed retained by this instance.
         */
        bool changed = false;
    };

    /**
     * @brief Cells retained by this instance.
     */
    std::vector<Cell> cells{};
    /**
     * @brief Module retained by this instance.
     */
    QString module{};
    /**
     * @brief Unit retained by this instance.
     */
    QString unit{}, scale /**< @brief Scale value or retained state. */ {},
        minimum /**< @brief Minimum value or retained state. */ {},
        maximum /**< @brief Maximum value or retained state. */ {},
        metadataSummary /**< @brief Metadata summary value or retained state. */ {};
};
} // namespace rnet::qt
