/**
 * @file window.h
 * @brief Window operations.
 */
#pragma once

namespace rnet::qt {
struct Row;

class TableModel;

class Filter;

class Window;
} // namespace rnet::qt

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
#include "../pe_image.h"
#include "../values.h"
#include "AppSettings.h"
#include "CanSendQueue.h"
#include "RnetClockValue.h"
#include "RnetDistanceValue.h"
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
 * @brief Returns the from u16 value.
 * @param s S supplied by the caller.
 * @return The from u16 result.
 */
QString fromU16(const std::u16string &s);
} // namespace rnet::qt
