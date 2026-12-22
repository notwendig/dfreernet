/**
 * @file main.cpp
 * @brief Main operations.
 */
#include "AppSettings.h"
#include "Filter.h"
#include "Languages.h"
#include "Row.h"
#include "StartupDialog.h"
#include "TableModel.h"
#include "UiError.h"
#include "Window.h"
#include "app_settings.h"
#include "i18n.h"
#include "window.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <cstdio>
using rnet::qt::UiError;

namespace {
/**
 * @brief Performs configure can for the current operation.
 * @param settings Settings supplied by the caller.
 * @throws UiError If input validation or the underlying operation fails.
 */
void configureCan(const rnet::qt::AppSettings &settings) {
    const auto interface = settings.validated().canInterface;
    QFile type("/sys/class/net/" + interface + "/type");
    if (!type.open(QIODevice::ReadOnly) || type.readAll().trimmed() != "280")
        throw UiError(QCoreApplication::translate(
                          "RNet", "Selected interface is not a Linux CAN interface: %1")
                          .arg(interface));
    const auto ip = QStandardPaths::findExecutable("ip");
    if (ip.isEmpty())
        throw UiError(QCoreApplication::translate(
            "RNet", "The ip command is required for CAN startup setup"));
    auto execute = [&](const QString &program, const QStringList &args) {
        QProcess process;
        process.start(program, args);
        if (!process.waitForStarted(3000))
            throw UiError(QCoreApplication::translate("RNet", "Could not start CAN setup: %1")
                              .arg(process.errorString()));
        if (!process.waitForFinished(5000)) {
            process.kill();
            process.waitForFinished();
            throw UiError(QCoreApplication::translate("RNet", "CAN setup timed out"));
        }
        if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
            auto detail = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
            if (detail.isEmpty())
                detail = QCoreApplication::translate("RNet", "ip command failed");
            return detail;
        }
        return QString();
    };
    auto run = [&](const QStringList &args) {
        auto detail = execute(ip, args);
        if (detail.isEmpty())
            return;
        const auto sudo = QStandardPaths::findExecutable("sudo");
        if (!sudo.isEmpty()) {
            auto elevated = args;
            elevated.prepend(ip);
            elevated.prepend("-n");
            detail = execute(sudo, elevated);
            if (detail.isEmpty())
                return;
        }
        throw UiError(QCoreApplication::translate("RNet", "CAN setup failed: %1").arg(detail));
    };
    run({"link", "set", "dev", interface, "down"});
    try {
        run({"link", "set", "dev", interface, "type", "can", "bitrate",
             QString::number(settings.canBitrate)});
    } catch (...) {
        try {
            run({"link", "set", "dev", interface, "up"});
        } catch (...) {
        }
        throw;
    }
    run({"link", "set", "dev", interface, "up"});
}
} // namespace

/**
 * @brief Runs this command-line tool or application event loop.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument vector; entries remain owned by the caller.
 * @return Exit status: zero on success, nonzero on failure.
 */
int main(int argc, char **argv) {
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("dfreernet");
    QCoreApplication::setOrganizationName("LocalRNet");
    QCoreApplication::setApplicationVersion(DFREERNET_VERSION);
    QGuiApplication::setApplicationDisplayName("dfreernet");
    // Keep existing user preferences when upgrading from the former Qt app name.
    QSettings settings;
    if (settings.allKeys().isEmpty()) {
        QSettings previous("LocalRNet", "R-net Qt");
        for (const auto &key : previous.allKeys())
            settings.setValue(key, previous.value(key));
        settings.sync();
    }
    QCommandLineParser parser;
    parser.setApplicationDescription(
        QCoreApplication::translate("RNet", "dfreernet — Dongle free R-Net Programmer"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(
        {"document", QCoreApplication::translate("RNet", "Open R-net document"), "file"});
    parser.addOption(
        {"output", QCoreApplication::translate("RNet", "Log directory"), "directory",
         QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + "/logs"});
    parser.addOption({"screenshot",
                      QCoreApplication::translate("RNet", "Save a screenshot of the open window"),
                      "file"});
    parser.addOption({"quit-after",
                      QCoreApplication::translate(
                          "RNet", "Close after the specified milliseconds (UI checks only)"),
                      "milliseconds"});
    parser.addOption(
        {"read-controller",
         QCoreApplication::translate("RNet", "Read the controller over SocketCAN (read only)"),
         "interface"});
    parser.addOption({"backup-directory",
                      QCoreApplication::translate("RNet", "New folder for the configuration read"),
                      "directory"});
    parser.addOption({"hazard-blink-test", QCoreApplication::translate(
                                               "RNet", "Start the configured hazard-light cycle")});
    parser.addOption(
        {"stationary-confirmed",
         QCoreApplication::translate("RNet", "Stationary operation and no need for driving "
                                             "explicitly confirmed")});
    parser.addOption(
        {"language", QCoreApplication::translate("RNet", "UI language (en_US or de_DE)"), "code"});
    parser.process(app);
    try {
        const auto preferences = rnet::qt::AppSettings::load();
        rnet::qt::applyAppFont(preferences.fontSize);
        auto &language = rnet::qt::languages();
        language.setLanguage(parser.isSet("language") ? parser.value("language")
                                                      : language.savedLanguage());
        int quitAfter = 0;
        if (parser.isSet("quit-after")) {
            bool valid = false;
            quitAfter = parser.value("quit-after").toInt(&valid);
            if (!valid || quitAfter < 1)
                throw UiError(QCoreApplication::translate("RNet", "Invalid close timeout"));
        }
        // No document opening, controller UI or automatic CAN task before consent.
        app.setQuitOnLastWindowClosed(false);
        {
            rnet::qt::StartupDialog notice;
            notice.placeOnSavedScreen();
            if (parser.isSet("screenshot"))
                QTimer::singleShot(1000, &notice,
                                   [&] { notice.grab().save(parser.value("screenshot")); });
            // UI-check timeout may reject the notice, but can never accept it.
            if (quitAfter)
                QTimer::singleShot(quitAfter, &notice, &QDialog::reject);
            if (notice.exec() != QDialog::Accepted)
                return 0;
        }
        app.setQuitOnLastWindowClosed(true);
        if (preferences.configureCanOnStartup) {
            try {
                configureCan(preferences);
            } catch (const std::exception &error) {
                QMessageBox::warning(nullptr,
                                     QCoreApplication::translate("RNet", "CAN startup setup"),
                                     rnet::qt::localizedError(error.what()));
            }
        }
        rnet::qt::Window window(parser.isSet("output") ? parser.value("output")
                                                       : preferences.logDirectory);
        if (parser.isSet("document"))
            window.openDocument(parser.value("document"));
        window.restoreWindowPlacement();
        if (parser.isSet("hazard-blink-test") && parser.isSet("read-controller"))
            throw UiError(QCoreApplication::translate(
                "RNet", "The light cycle cannot start together with a controller read"));
        if (parser.isSet("read-controller")) {
            if (!parser.isSet("stationary-confirmed") || !parser.isSet("backup-directory"))
                throw UiError(QCoreApplication::translate(
                    "RNet", "Reading the controller requires confirmed stationary "
                            "operation and a new backup folder"));
            QTimer::singleShot(0, &window, [&] {
                try {
                    window.startControllerRead(parser.value("read-controller"),
                                               parser.value("backup-directory"), true);
                } catch (const std::exception &error) {
                    QMessageBox::warning(&window,
                                         QCoreApplication::translate("RNet", "Read controller"),
                                         rnet::qt::localizedError(error.what()));
                }
            });
        }
        if (parser.isSet("hazard-blink-test") && !parser.isSet("read-controller"))
            QTimer::singleShot(0, &window, [&window] { window.requestBlinkCycle(); });
        if (parser.isSet("screenshot"))
            QTimer::singleShot(1000, &window,
                               [&] { window.grab().save(parser.value("screenshot")); });
        if (quitAfter)
            QTimer::singleShot(quitAfter, &window, &QWidget::close);
        return app.exec();
    } catch (const std::exception &error) {
        std::fprintf(stderr, "dfreernet: %s\n", error.what());
        QMessageBox::critical(nullptr,
                              QCoreApplication::translate("RNet", "dfreernet could not start"),
                              rnet::qt::localizedError(error.what()));
        return 1;
    }
}
