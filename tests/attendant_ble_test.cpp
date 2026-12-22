#include "ble_protocol.hpp"
#include "ble_bridge.hpp"
#include "attendant_controller.hpp"
#include <QTemporaryDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QtTest>
using namespace attendant;
class BleTest final:public QObject {
    Q_OBJECT
    const QByteArray key_=QByteArray::fromHex("00112233445566778899aabbccddeeff");
    QByteArray challenge_;
    static ble::Status state(BleBridge &bridge){return *ble::decodeStatus(bridge.status());}
    bool send(BleBridge &bridge,quint32 &sequence,ble::Operation op,int x=0,int y=0,int speed=0){
        const auto current=state(bridge);return bridge.command(ble::signCommand(ble::Command{op,++sequence,current.tick,current.generation,x,y,speed},key_,challenge_));
    }
private slots:
    void androidWireVectors(){
        const auto challenge=QByteArray::fromHex("000102030405060708090a0b0c0d0e0f");
        QCOMPARE(ble::authenticationTag(key_,challenge).toHex(),QByteArray("105e4980b1b7a26a880a04b2ad91e4c1"));
        QCOMPARE(ble::serverAuthenticationTag(key_,challenge).toHex(),QByteArray("1bd3c010a129b359f87e35236d6a6e84"));
        const auto status=ble::decodeStatus(QByteArray::fromHex("01ef0214b9472ffeefcdab004523010078563412"));QVERIFY(status);
        QCOMPARE(status->x,-71);QCOMPARE(status->generation,0x12345u);
        const ble::Command command{ble::Operation::Axes,0x12345678,0xabcdef,0x12345,-71,71};
        QCOMPARE(ble::signCommand(command,key_,challenge).toHex(),QByteArray("0878563412efcdab4523b947f622656fe4a7d815"));
    }
    void sessionRequiresKeyFreshnessGenerationAndIncreasingSequence(){
        ble::Session session(key_);const auto challenge=session.connect(10);
        ble::Command command{ble::Operation::Take,1,20,7};const auto frame=ble::signCommand(command,key_,challenge);
        QVERIFY(!session.accept(frame,20,7));
        QVERIFY(session.authenticate(ble::authenticationTag(key_,challenge),11));
        QVERIFY(session.accept(frame,20,7));QVERIFY(!session.accept(frame,21,7));
        command.sequence=2;command.tick=30;QVERIFY(!session.accept(ble::signCommand(command,key_,challenge),30,8));
        QVERIFY(!session.accept(ble::signCommand(command,key_,challenge),231,7));QVERIFY(!session.accept(ble::signCommand(command,key_,challenge),29,7));
        QVERIFY(session.accept(ble::signCommand(command,key_,challenge),30,7));
        const auto next=session.connect(40);QVERIFY(next!=challenge);QVERIFY(!session.authenticate(ble::authenticationTag(key_,challenge),41));
        QVERIFY(!session.authenticate(QByteArray(16,'x'),42));QVERIFY(!session.authenticate(QByteArray(),43));QVERIFY(session.locked());
        session.connect(100);QVERIFY(!session.authenticate(ble::authenticationTag(key_,next),60101));
        QVERIFY(ble::authenticationTag(key_,challenge)!=ble::serverAuthenticationTag(key_,challenge));
    }
    void duplicatePeripheralConnectionSignalsPreserveTheSession(){
        AttendantController controller;controller.registerOnDataFrame();
        BleBridge bridge(&controller,key_);quint32 sequence=0;
        challenge_=bridge.connected();QVERIFY(bridge.isConnected());
        QVERIFY(bridge.authenticate(ble::authenticationTag(key_,challenge_)));
        QVERIFY(send(bridge,sequence,ble::Operation::Take));
        const auto generation=state(bridge).generation;
        QCOMPARE(bridge.connected(),challenge_);QVERIFY(state(bridge).flags&ble::Authenticated);
        QCOMPARE(state(bridge).generation,generation);QVERIFY(controller.remoteInputActive());
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,0,100));
        bridge.disconnected();QVERIFY(!bridge.isConnected());QVERIFY(!controller.remoteInputActive());
        const auto next=bridge.connected();QVERIFY(next!=challenge_);
        QVERIFY(!bridge.authenticate(ble::authenticationTag(key_,challenge_)));
        QCOMPARE(controller.canTxCount(),QString("0"));
    }
    void rejectsMalformedAxesOpcodesSpeedsAndStatus(){
        ble::Command command{ble::Operation::Axes,1,4,2,71,71,0};QVERIFY(ble::decodeCommand(ble::encode(command)));
        command.x=101;command.y=0;QVERIFY(!ble::decodeCommand(ble::encode(command)));
        command.x=command.y=100;QVERIFY(!ble::decodeCommand(ble::encode(command)));
        command.operation=ble::Operation::SetSpeed;command.speed=101;QVERIFY(!ble::decodeCommand(ble::encode(command)));
        QVERIFY(!ble::decodeCommand(QByteArray(20,'\0')));
        ble::Status status;QCOMPARE(ble::encode(status).size(),20);QVERIFY(ble::decodeStatus(ble::encode(status)));
        status.flags=ble::CanResume;QVERIFY(ble::decodeStatus(ble::encode(status)));
        status.mode=3;QVERIFY(!ble::decodeStatus(ble::encode(status)));
    }
    void commandMacRejectsTamperingAndTicksCanWrap(){
        ble::Session session(key_);const auto challenge=session.connect(0);QVERIFY(session.authenticate(ble::authenticationTag(key_,challenge),0));
        const ble::Command command{ble::Operation::Axes,1,0xffffff,0x12345,0,100};
        auto packet=ble::signCommand(command,key_,challenge);QCOMPARE(packet.size(),20);
        packet[10]=char(50);QVERIFY(!session.accept(packet,0x1000000,0x12345));QCOMPARE(session.acknowledged(),0u);
        QVERIFY(session.accept(ble::signCommand(command,key_,challenge),0x1000000,0x12345));
        packet[19]=char(packet[19]^1);QVERIFY(!session.accept(packet,0x1000000,0x12345));
        QVERIFY(!session.accept(packet,0x1000000,0x12345));QVERIFY(session.locked());QVERIFY(!session.authenticated());
    }
    void metadataIsBoundedOrderedAndExpires(){
        const auto original=QByteArray(800,'a');auto parts=ble::fragments(original,42);QVERIFY(parts.size()>1);
        ble::Reassembly read;std::optional<QByteArray> result;
        for(const auto &part:parts){QVERIFY(part.size()<=20);result=read.receive(part,100);}QVERIFY(result);QCOMPARE(*result,original);
        QVERIFY(!read.receive(parts[0],200));QVERIFY(!read.receive(parts[2],201));QVERIFY(!read.receive(parts[1],202));
        QVERIFY(!read.receive(parts[0],200));QVERIFY(!read.receive(parts[1],3201));
        QVERIFY(ble::fragments(QByteArray(4096,'x'),3).isEmpty());
    }
    void keyFileIsPrivatePersistentAndValidated(){
        QTemporaryDir temp;const auto path=temp.filePath("key");const auto first=ble::loadOrCreateKey(path);
        QCOMPARE(first.size(),16);QCOMPARE(ble::loadOrCreateKey(path),first);
        QVERIFY(!(QFileInfo(path).permissions()&(QFileDevice::ReadGroup|QFileDevice::ReadOther|QFileDevice::WriteGroup|QFileDevice::WriteOther)));
        QFile file(path);QVERIFY(file.open(QIODevice::WriteOnly));file.write("not a key");file.close();QVERIFY_EXCEPTION_THROWN(ble::loadOrCreateKey(path),std::runtime_error);
    }
    void remoteControlsWholeOfflineBgmAndLocalHeartbeatCannotOverride(){
        AttendantController controller;controller.registerOnDataFrame();controller.setApplicationActive(false);
        BleBridge bridge(&controller,key_);quint32 sequence=0;const auto challenge=bridge.connected();challenge_=challenge;
        QVERIFY(!send(bridge,sequence,ble::Operation::Take));QVERIFY(!controller.attendantControl());
        QVERIFY(bridge.authenticate(ble::authenticationTag(key_,challenge)));
        QVERIFY(send(bridge,sequence,ble::Operation::Take));QVERIFY(controller.remoteInputActive());QVERIFY(controller.attendantControl());
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,100,0));QCOMPARE(controller.outputX(),100);
        controller.setAxes(0,0);QCOMPARE(controller.outputX(),100);
        controller.setApplicationActive(true);controller.setApplicationActive(false);QCOMPARE(controller.outputX(),100);
        QVERIFY(send(bridge,sequence,ble::Operation::SetSpeed,0,0,100));QCOMPARE(controller.inputLimit(),100);
        QVERIFY(send(bridge,sequence,ble::Operation::Mode));QCOMPARE(controller.modeNumber(),2);
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,100,0));QVERIFY(controller.seatAxis()!=SeatAxis::Lift);
        QVERIFY(send(bridge,sequence,ble::Operation::Return));QVERIFY(!controller.attendantControl());QVERIFY(!controller.remoteInputActive());
        QVERIFY(!controller.controlSuspended());QCOMPARE(controller.outputX(),0);
        QVERIFY(send(bridge,sequence,ble::Operation::Take));QVERIFY(controller.attendantControl());
        QVERIFY(send(bridge,sequence,ble::Operation::Pause));QVERIFY(controller.controlSuspended());QVERIFY(!controller.attendantControl());
        QVERIFY(send(bridge,sequence,ble::Operation::Resume));QVERIFY(!controller.controlSuspended());QVERIFY(!controller.attendantControl());
        QCOMPARE(controller.canTxCount(),QString("0"));
    }
    void remoteCannotMoveAnAxisWithoutAssignedGraphic(){
        AttendantController controller;controller.registerOnDataFrame();
        const QJsonObject labels{{"schema",2},{"modes",QJsonObject()},{"profiles",QJsonObject()},{"axes",QJsonObject()},
                                 {"axis_displays",QJsonObject{{"32",31},{"33",61},{"36",31}}},
                                 {"axis_enabled",QJsonObject{{"32",false},{"33",false},{"36",true}}}};
        QVERIFY(controller.setConfiguredNames(labels));BleBridge bridge(&controller,key_);quint32 sequence=0;
        challenge_=bridge.connected();QSignalSpy metadata(&bridge,&BleBridge::metadataChanged);
        QVERIFY(bridge.authenticate(ble::authenticationTag(key_,challenge_)));
        QCOMPARE(QJsonDocument::fromJson(metadata.last().at(0).toByteArray()).object().value("axis_displays").toObject(),QJsonObject({{"32",0},{"33",0},{"36",31}}));
        QVERIFY(send(bridge,sequence,ble::Operation::Take));QVERIFY(send(bridge,sequence,ble::Operation::Mode));
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,0,100));QCOMPARE(controller.outputY(),0);
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,100,0));QCOMPARE(controller.seatAxis(),SeatAxis::Function5);
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,0,100));QCOMPARE(controller.outputY(),100);
        auto empty=labels;empty["axis_displays"]=QJsonObject();QVERIFY(controller.setConfiguredNames(empty));
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,0,100));QCOMPARE(controller.outputY(),0);
        QVERIFY(send(bridge,sequence,ble::Operation::Axes,100,0));QCOMPARE(controller.outputX(),0);
        QCOMPARE(controller.canTxCount(),QString("0"));
    }
    void configuredRemoteButtonsAndSharedDisplayMetadata(){
        AttendantController controller;controller.registerOnDataFrame();
        BleBridge bridge(&controller,key_);quint32 sequence=0;
        challenge_=bridge.connected();QVERIFY(bridge.authenticate(ble::authenticationTag(key_,challenge_)));
        const auto metadata=QJsonDocument::fromJson(bridge.metadata()).object();
        QVERIFY(metadata.value("remote_functions").toBool());
        QVERIFY(metadata.value("softkeys").isObject());QVERIFY(metadata.value("telemetry").isObject());
        QVERIFY(!controller.invokeRemoteButtonFunction(59));
        QVERIFY(send(bridge,sequence,ble::Operation::Take));
        QVERIFY(controller.invokeRemoteButtonFunction(59));
        QVERIFY(!controller.invokeRemoteButtonFunction(255));
        const int before=controller.modeNumber();
        QVERIFY(send(bridge,sequence,ble::Operation::ButtonFunction,0,0,14));
        QCOMPARE(controller.modeNumber(),2);QVERIFY(before!=controller.modeNumber());
        const ble::Command button{ble::Operation::ButtonFunction,1,1,1,0,0,59};
        const auto decoded=ble::decodeCommand(ble::encode(button));QVERIFY(decoded);QCOMPARE(decoded->speed,59);
        QVERIFY(send(bridge,sequence,ble::Operation::Return));
        QVERIFY(!controller.invokeRemoteButtonFunction(59));
    }
    void remoteTimeoutAndDisconnectReturnWithoutLocalTimerKeepingItAlive(){
        AttendantController controller;controller.registerOnDataFrame();BleBridge bridge(&controller,key_);quint32 sequence=0;
        challenge_=bridge.connected();QVERIFY(bridge.authenticate(ble::authenticationTag(key_,challenge_)));
        QVERIFY(send(bridge,sequence,ble::Operation::Take));QVERIFY(send(bridge,sequence,ble::Operation::Axes,80,0));
        for(int i=0;i<20;++i){controller.setAxes(0,0);QTest::qWait(20);}
        QVERIFY(!controller.remoteInputActive());QVERIFY(controller.controlSuspended());QCOMPARE(controller.outputX(),0);
        controller.setControlSuspended(false);QVERIFY(send(bridge,sequence,ble::Operation::Take));
        bridge.disconnected();QVERIFY(!controller.remoteInputActive());QVERIFY(controller.controlSuspended());QVERIFY(!controller.attendantControl());
        QVERIFY(!send(bridge,sequence,ble::Operation::Take));QCOMPARE(controller.canTxCount(),QString("0"));
    }
};
QTEST_GUILESS_MAIN(BleTest)
#include "attendant_ble_test.moc"
