#include "remote_window.hpp"
#include "remote_ui_controller.hpp"
#include <QComboBox>
#include <QCoreApplication>
#include <QBluetoothLocalDevice>
#include <QFormLayout>
#include <QGroupBox>
#include <QLineEdit>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>
#include <QFile>
#include <QStandardPaths>
#include <QRegularExpression>
namespace attendant {
namespace {QString text(const char *s){return QCoreApplication::translate("RNet",s);}}
RemoteWindow::RemoteWindow(RemoteClient *client,QWidget *parent)
    :RemoteWindow(new RemoteUiController(client),parent) {}
RemoteWindow::RemoteWindow(RemoteUiController *controller,QWidget *parent)
    :AttendantWindow(controller,parent) {
    controller->setParent(this);
    auto *client=controller->client();
    auto *connection=new QGroupBox(text("BLE connection"),this);
    connection->setObjectName("connectionGroup");
    auto *form=new QFormLayout(connection);
#ifndef Q_OS_ANDROID
    auto *adapters=new QComboBox(connection);adapters->setObjectName("adapterBox");
    adapters->addItem(text("Default Bluetooth adapter"),QString());
    for(const auto &adapter:QBluetoothLocalDevice::allDevices()) {
        adapters->addItem(adapter.name()+" · "+adapter.address().toString(),adapter.address().toString());
        if(adapter.address()==client->adapter())adapters->setCurrentIndex(adapters->count()-1);
    }
    form->addRow(text("Bluetooth adapter"),adapters);
    connect(adapters,&QComboBox::currentIndexChanged,this,[client,adapters]{client->setAdapter(QBluetoothAddress(adapters->currentData().toString()));});
#endif
    auto *devices=new QComboBox(connection);devices->setObjectName("devicesBox");
    auto *key=new QLineEdit(connection);key->setObjectName("keyEdit");key->setEchoMode(QLineEdit::Password);key->setMaxLength(32);
    key->setPlaceholderText(text("rnetbridge connection key (32 hex characters)"));
    auto *search=new QPushButton(text("Search"),connection);search->setObjectName("scanButton");
    auto *join=new QPushButton(text("Connect"),connection);join->setObjectName("connectButton");
    QString saved=QSettings().value("ble/key").toString();
    QFile localKey(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)+"/LocalRNet/qt_attendant/ble-key");
    if(localKey.open(QIODevice::ReadOnly)) {
        const auto candidate=QString::fromLatin1(localKey.readAll()).trimmed();
        if(QRegularExpression("^[0-9a-fA-F]{32}$").match(candidate).hasMatch())saved=candidate;
    }
    key->setText(saved);
    form->addRow(search,devices);form->addRow(key,join);
    qobject_cast<QVBoxLayout *>(layout())->insertWidget(2,connection);
    connect(client,&RemoteClient::devicesChanged,this,[client,devices]{devices->clear();devices->addItems(client->deviceNames());});
    connect(search,&QPushButton::clicked,client,&RemoteClient::scan);
    connect(join,&QPushButton::clicked,this,[client,devices,key]{client->connectDevice(devices->currentIndex(),key->text());});
    connect(this,&AttendantWindow::bleEnabledRequested,this,[client,connection](bool enabled){
        if(!enabled)client->disconnectDevice();
        connection->setVisible(!client->ready());
    });
    const auto refresh=[this,client,connection,search,join,devices]{
        connection->setVisible(!client->ready());
        search->setEnabled(!client->ready());join->setEnabled(!client->ready()&&devices->count()>0);
        setBleEnabled(client->ready());setBleStatus(client->message());
    };
    connect(client,&RemoteClient::changed,this,refresh);
    connect(client,&RemoteClient::devicesChanged,this,refresh);
    refresh();
#ifdef Q_OS_ANDROID
    setWindowState(Qt::WindowFullScreen);
#endif
}
}
