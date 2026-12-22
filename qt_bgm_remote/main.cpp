/**
 * @file main.cpp
 * @brief Main operations.
 */
#include "../qt_attendant/app_icon.h"
#include "RemoteClient.h"
#include "RemoteWindow.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTimer>
#include <QTranslator>

/**
 * @brief Runs this command-line tool or application event loop.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument vector; entries remain owned by the caller.
 * @return Exit status: zero on success, nonzero on failure.
 */
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setOrganizationName("LocalRNet");
    app.setApplicationName("bgm_remote");
    app.setApplicationVersion("2.0.2");
    app.setWindowIcon(attendant::applicationIcon());
    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({"demo", "Offline demonstration; do not open Bluetooth."});
    parser.addOption({"seating", "Show seating in offline demonstration."});
    parser.addOption({"language", "de_DE or en_US.", "language"});
    parser.addOption({"screenshot", "Offline demonstration screenshot.", "file"});
    parser.addOption(
        {"quit-after", "Offline demonstration exit after milliseconds.", "milliseconds"});
    parser.process(app);
    if ((parser.isSet("screenshot") || parser.isSet("quit-after") || parser.isSet("seating")) &&
        !parser.isSet("demo"))
        return 2;
    const auto language = parser.isSet("language")                    ? parser.value("language")
                          : QLocale::system().name().startsWith("de") ? "de_DE"
                                                                      : "en_US";
    QTranslator german, qtGerman;
    if (language == "de_DE") {
        if (!german.load(":/i18n/rnet_de_DE.qm"))
            return 2;
        app.installTranslator(&german);
        if (qtGerman.load("qtbase_de", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
            app.installTranslator(&qtGerman);
    } else if (language != "en_US")
        return 2;
    attendant::RemoteClient client;
    attendant::RemoteWindow window(&client);
    QObject::connect(
        &app, &QGuiApplication::applicationStateChanged, &window,
        [&](Qt::ApplicationState state) { client.setForeground(state == Qt::ApplicationActive); });
    if (parser.isSet("demo"))
        client.demonstrate(parser.isSet("seating") ? 2 : 1);
    window.show();
    if (parser.isSet("screenshot"))
        QTimer::singleShot(350, &window, [&] {
            if (!window.grab().save(parser.value("screenshot")))
                app.exit(2);
        });
    if (parser.isSet("quit-after")) {
        bool ok = false;
        const auto delay = parser.value("quit-after").toInt(&ok);
        if (!ok || delay < 500 || delay > 60000)
            return 2;
        QTimer::singleShot(delay, &app, &QCoreApplication::quit);
    }
    return app.exec();
}
