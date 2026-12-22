/**
 * @file window.cpp
 * @brief Window operations.
 */
#include "Window.h"
#include "../catalog/RndDecoder.h"
#include "../runtime_resources.h"
#include "CanFrameTable.h"
#include "CanHeartbeatIndicator.h"
#include "CanViewControls.h"
#include "Filter.h"
#include "HazardBlinkCycle.h"
#include "Languages.h"
#include "ParameterValueEditor.h"
#include "Row.h"
#include "SettingsDialog.h"
#include "SleepInhibitor.h"
#include "TableModel.h"
#include "UiError.h"
#include "controller_write_result.h"
#include "i18n.h"
#include "internal/window/functions.h"
#include "ui_clock_settings.h"
#include "ui_distance_dialog.h"
#include "ui_system_timers_dialog.h"
#include "window.h"
#include <QScopedValueRollback>
#include <QSocketNotifier>
#include <QtWidgets>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <set>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace rnet::qt {
/** @brief Implementation details for rnet::qt::detail_window. */
namespace detail_window {

QString powerModuleTripDescription(unsigned code) {
    // Power-module meanings from open-rnet/docs/RNET_ERROR_CODES.md.
    switch (code) {
    case 0x1506:
        return QCoreApplication::translate("RNet", "M2 solenoid brake fault");
    case 0x2f01:
        return QCoreApplication::translate("RNet", "Joystick out of center");
    case 0x8104:
        return QCoreApplication::translate("RNet", "Unexpected CAN payload length");
    case 0x810d:
        return QCoreApplication::translate("RNet", "Configuration repository node missing");
    default:
        return QCoreApplication::translate("RNet", "Unknown fault description");
    }
}

QColor accessColor(int level) {
    static const QColor colors[]{QColor("#FFEB3B"), QColor("#4CAF50"), QColor("#1976D2"),
                                 QColor("#D32F2F")};
    return level >= 0 && level < 4 ? colors[level] : QColor(Qt::gray);
}

std::filesystem::path path(const QString &s) {
    return std::filesystem::path(s.toStdString());
}

QString hex(unsigned n) {
    return "0x" + QString::number(n, 16).toUpper();
}

QByteArray array(const Bytes &b) {
    return QByteArray(reinterpret_cast<const char *>(b.data()), qsizetype(b.size()));
}

void writeNew(const QString &name, const Bytes &b) {
    QFile f(name);
    if (!f.open(QIODevice::WriteOnly | QIODevice::NewOnly))
        throw UiError(
            (QCoreApplication::translate("RNet", "Cannot create a new file: ") + f.errorString())
                .toStdString());
    if (f.write(array(b)) != qsizetype(b.size()) || !f.flush()) {
        f.remove();
        throw UiError(QCoreApplication::translate("RNet", "Could not save the complete file"));
    }
}

QString csv(QString s) {
    s.replace('"', "\"\"");
    return '"' + s + '"';
}

bool implemented(unsigned id) {
    return id == 57665 || id == 57664 || id == 57636 || id == 57601 || id == 57603 || id == 57604 ||
           id == 57643 || id == 32844 || id == 32831 || id == 32939 || id == 32803 || id == 32804 ||
           id == 32956 || id == 32955 || id == 32957 || id == 33390 || id == 33343 || id == 33208 ||
           id == 33392 || id == 33395 || id == 32817 || id == 33107 || id == 32979 || id == 33051 ||
           id == 33182 || id == systemLogsCommand || id == diagnosticsCommand;
}

bool isSystemTestCommand(unsigned id) {
    switch (id) {
    case 32956:
    case 32955:
    case 32957:
    case 33390:
    case 33343:
    case 33208:
    case 33392:
    case 33395:
    case 32817:
    case 33107:
        return true;
    default:
        return false;
    }
}

bool systemTestFrame(unsigned command, unsigned id, bool extended) {
    const auto family = [id, extended](unsigned value) {
        return extended && (id & 0xfffff0ffu) == value;
    };
    switch (command) {
    case 32956: // PM: observed heartbeat, current and battery families.
        return family(0x0c140000) || family(0x14300000) || family(0x1c0c0000) ||
               (extended && id == 0x0c280000);
    case 32957: // JSM: heartbeat, joystick and speed-setting families.
        return (!extended && id == 0x00e) ||
               (extended && (id == 0x03c30f0f || family(0x02000000) || family(0x0a040000)));
    case 32817:
    case 33107:
        return family(0x02000000);
    default:
        return true; // No verified module-specific decoder: show raw bus traffic.
    }
}

void fillMetadata(Row &row, const ParameterDefinition &parameter, bool numeric) {
    auto prefix = fromU16(parameter.option_texts[0]);
    if (prefix == QStringLiteral("u"))
        prefix = QString::fromUtf8("µ");
    row.unit = prefix + fromU16(parameter.option_texts[2]);
    if (row.unit.isEmpty())
        row.unit = QStringLiteral("—");
    row.scale = parameter.metadata[8] && parameter.metadata[9]
                    ? QStringLiteral("%1:%2").arg(parameter.metadata[8]).arg(parameter.metadata[9])
                    : QStringLiteral("—");
    if (numeric) {
        row.minimum =
            QString::number(parameter.signed_storage ? qint64(qint32(parameter.metadata[4]))
                                                     : qint64(parameter.metadata[4]));
        row.maximum =
            QString::number(parameter.signed_storage ? qint64(qint32(parameter.metadata[5]))
                                                     : qint64(parameter.metadata[5]));
    } else
        row.minimum = row.maximum = QStringLiteral("—");
    row.metadataSummary =
        QStringLiteral("%1 · %2 · %3–%4").arg(row.unit, row.scale, row.minimum, row.maximum);
}
} // namespace detail_window

using namespace detail_window;

// namespace
QString fromU16(const std::u16string &s) {
    return QString::fromStdU16String(s);
}

} // namespace rnet::qt
