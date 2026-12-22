#include "remote_client.hpp"
#include "remote_window.hpp"
#include "app_icon.hpp"
#include "tray_controller.hpp"
#include "remote_ui_controller.hpp"
#include <QApplication>
#include <QCommandLineParser>
#include <QTranslator>
#include <QLocale>
#include <QLibraryInfo>
#include <QTimer>
#include <QSettings>
#include <QFile>
#include <QStandardPaths>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdio>
int main(int argc,char **argv){
    QApplication app(argc,argv);app.setOrganizationName("LocalRNet");app.setApplicationName("qt_attendant");app.setApplicationVersion("2.0.2");
    app.setWindowIcon(attendant::applicationIcon());
    QCommandLineParser parser;parser.addHelpOption();parser.addVersionOption();
    parser.addOption({"adapter","Linux Bluetooth adapter address.","address"});
    parser.addOption({"probe","Read-only BLE connection/status check; never request control."});
    parser.addOption({"key-file","rnetbridge connection key for --probe.","file"});
    parser.addOption({"start-in-tray","Start in the Linux system tray."});
    parser.addOption({"minimize-to-tray","Minimize to the Linux system tray."});
    parser.addOption({"no-tray","Disable the Linux system tray."});
    parser.addOption({"ble","Compatibility option; BGM always uses BLE."});
    parser.addOption({"demo","Offline demonstration; do not open Bluetooth."});parser.addOption({"seating","Show seating in offline demonstration."});
    parser.addOption({"language","de_DE or en_US.","language"});parser.addOption({"screenshot","Offline demonstration screenshot.","file"});parser.addOption({"quit-after","Offline demonstration exit after milliseconds.","milliseconds"});parser.process(app);
    if((parser.isSet("screenshot")||parser.isSet("quit-after")||parser.isSet("seating"))&&!parser.isSet("demo"))return 2;
    const auto language=parser.isSet("language")?parser.value("language"):QLocale::system().name().startsWith("de")?"de_DE":"en_US";
    QTranslator german,qtGerman;if(language=="de_DE") {if(!german.load(":/i18n/rnet_de_DE.qm"))return 2;app.installTranslator(&german);if(qtGerman.load("qtbase_de",QLibraryInfo::path(QLibraryInfo::TranslationsPath)))app.installTranslator(&qtGerman);}
    else if(language!="en_US")return 2;
    attendant::RemoteClient client;
    if(parser.isSet("adapter"))client.setAdapter(QBluetoothAddress(parser.value("adapter")));
    if(parser.isSet("probe")) {
        if(parser.isSet("demo"))return 2;
        QFile keyFile(parser.isSet("key-file")?parser.value("key-file"):
            QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/LocalRNet/qt_attendant/ble-key");
        if(!keyFile.open(QIODevice::ReadOnly)){std::fprintf(stderr,"Cannot read rnetbridge connection key\n");return 2;}
        const auto key=QString::fromLatin1(keyFile.readAll()).trimmed();bool connecting=false,requested=false;
        QObject::connect(&client,&attendant::RemoteClient::devicesChanged,&app,[&]{
            if(!connecting&&!client.deviceNames().isEmpty()){connecting=true;client.connectDevice(0,key);}
        });
        QObject::connect(&client,&attendant::RemoteClient::changed,&app,[&]{
            if(!client.ready())return;
            if(!requested){requested=true;client.action(attendant::ble::Operation::Metadata);return;}
            if(client.state().ack==0)return;
            const auto result=QJsonDocument(QJsonObject{{"backend",client.names().value("backend")},
                {"authenticated",true},{"metadata_fresh",client.metadataFresh()},
                {"command_acknowledged",client.state().ack>0},
                {"control_enabled",bool(client.state().flags&attendant::ble::Enabled)},
                {"owned",bool(client.state().flags&attendant::ble::Owned)},
                {"status",client.names().value("status")}}).toJson(QJsonDocument::Compact);
            std::puts(result.constData());app.exit(0);
        });
        QTimer::singleShot(45000,&app,[&]{std::fprintf(stderr,"BLE probe timed out: %s\n",client.message().toUtf8().constData());app.exit(2);});
        QTimer::singleShot(0,&client,&attendant::RemoteClient::scan);
        return app.exec();
    }
    attendant::RemoteWindow window(&client);
    QObject::connect(&app,&QGuiApplication::applicationStateChanged,&window,[&](Qt::ApplicationState state){client.setAxes(0,0);client.setForeground(state!=Qt::ApplicationHidden&&state!=Qt::ApplicationSuspended);});
    if(parser.isSet("demo"))client.demonstrate(parser.isSet("seating")?2:1);
    window.show();
#ifndef Q_OS_ANDROID
    QSettings settings;
    auto *uiController=window.findChild<attendant::RemoteUiController *>();
    attendant::TrayController tray(&window,uiController,settings,
        {parser.isSet("start-in-tray"),parser.isSet("minimize-to-tray"),parser.isSet("no-tray")||parser.isSet("demo")});
#endif
    if(parser.isSet("screenshot"))QTimer::singleShot(350,&window,[&]{if(!window.grab().save(parser.value("screenshot")))app.exit(2);});
    if(parser.isSet("quit-after")){bool ok=false;const auto delay=parser.value("quit-after").toInt(&ok);if(!ok||delay<500||delay>60000)return 2;QTimer::singleShot(delay,&app,&QCoreApplication::quit);}
    return app.exec();
}
