#include "attendant_window.hpp"
#include "attendant_controller.hpp"
#include "joystick_view.hpp"
#include "playback_window.hpp"
#include "seat_panel.hpp"
#include "seat_view.hpp"
#include "seat_scene_3d.hpp"
#include "cjsm_softkey.hpp"
#include "hotkey_hint.hpp"
#include "battery_gauge.hpp"
#include <QDialog>
#include <QFile>
#include <QDialogButtonBox>
#include <QKeySequenceEdit>
#include <QCheckBox>
#include <QLineEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QTabWidget>
#include <QSettings>
#include <QTemporaryDir>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QGraphicsPathItem>
#include <QAbstractGraphicsShapeItem>
#include <QApplication>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QSlider>
#include <QTouchEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QTranslator>
#include <QtTest>
#include <cmath>
#include <memory>

using namespace attendant;
class WidgetsTest : public QObject {
    Q_OBJECT
    QTemporaryDir preferencesDir;
    std::unique_ptr<AttendantController> control;
    std::unique_ptr<AttendantWindow> window;
    JoystickView *pad=nullptr;
    QPushButton *button(const char *name){return window->findChild<QPushButton *>(name);}
    QPoint point(double x,double y){return pad->mapFromScene(QPointF(x,-y));}
    void take(){QTest::mouseClick(button("takeControlButton"),Qt::LeftButton);}
    void press(){QTest::mousePress(pad->viewport(),Qt::LeftButton,Qt::NoModifier,point(0,0));}
    void move(double x,double y){QTest::mouseMove(pad->viewport(),point(x,y),20);}
    void release(){QTest::mouseRelease(pad->viewport(),Qt::LeftButton);}
    CapturePlayback capture() {
        return {{QVariantMap{{"time",0.0},{"phase","Start"},{"owner",-1},{"x",0},{"y",0}},
                 QVariantMap{{"time",5.0},{"phase","Confirmed"},{"owner",0},{"x",0},{"y",0}},
                 QVariantMap{{"time",10.0},{"phase","Joystick"},{"owner",0},{"x",50},{"y",-20}},
                 QVariantMap{{"time",20.0},{"phase","Off"},{"owner",-1},{"x",0},{"y",0}}},20,4,{}};
    }
private slots:
    void initTestCase(){
        QApplication::setQuitOnLastWindowClosed(false);
        QCoreApplication::setOrganizationName("RNetTests");QCoreApplication::setApplicationName("attendant_widgets");
        QSettings::setDefaultFormat(QSettings::IniFormat);QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,preferencesDir.path());
    }
    void init(){
        QSettings().clear();
        control=std::make_unique<AttendantController>();control->registerOnDataFrame();
        window=std::make_unique<AttendantWindow>(control.get());window->show();window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));
        pad=window->findChild<JoystickView *>("joystickPad");QVERIFY(pad);
        window->syncApplicationActive();QVERIFY(button("takeControlButton")->isEnabled());
    }
    void cleanup(){control->stop();window.reset();control.reset();}
    void batteryGaugeShowsReceivedPercentageInBothModes(){
        auto *gauge=window->findChild<BatteryGauge *>("batteryGauge");QVERIFY(gauge);QVERIFY(gauge->isVisible());
        QCOMPARE(gauge->percent(),-1);
        auto *observer=control->findChild<CanObserver *>();QVERIFY(observer);
        observer->dataFrame(BatteryStatus::frameId,QByteArray::fromHex("32"));QCOMPARE(gauge->percent(),50);
        QCOMPARE(gauge->accessibleDescription(),QString("Battery: 50%"));
        take();QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),2);
        QVERIFY(gauge->isVisible());QCOMPARE(gauge->percent(),50);
        observer->dataFrame(BatteryStatus::frameId,QByteArray::fromHex("64"));QCOMPARE(gauge->percent(),100);
        QVERIFY(window->rect().contains(QRect(gauge->mapTo(window.get(),QPoint()),gauge->size())));
        control->systemPowerOffRequested();QCOMPARE(gauge->percent(),-1);
        QCOMPARE(control->canTxCount(),QString("0"));
    }
    void batteryGaugeUsesConfiguredBarsAndAlarm(){
        const QJsonObject labels{{"schema",1},{"modes",QJsonObject()},{"profiles",QJsonObject()},
            {"axes",QJsonObject()},{"battery_warning",QJsonObject{{"flash_bars",2},{"audible_alarm",false}}}};
        QVERIFY(control->setConfiguredNames(labels));
        auto *gauge=window->findChild<BatteryGauge *>("batteryGauge");
        auto *observer=control->findChild<CanObserver *>();
        QVERIFY(gauge&&observer);
        observer->dataFrame(BatteryStatus::frameId,QByteArray::fromHex("15")); // 21%, three bars.
        QVERIFY(!gauge->warningActive());
        observer->dataFrame(BatteryStatus::frameId,QByteArray::fromHex("14"));
        QVERIFY(gauge->warningActive());
        QCOMPARE(gauge->accessibleDescription(),QString("Low battery: 20%"));
        const QImage bright=gauge->grab().toImage();
        QTRY_VERIFY_WITH_TIMEOUT(gauge->grab().toImage()!=bright,1200);
        QVERIFY(gauge->warningActive());
        control->systemPowerOffRequested();
        QVERIFY(!gauge->warningActive());

        BatteryGauge standalone;
        QSignalSpy alarm(&standalone,&BatteryGauge::alarmRequested);
        standalone.setReading(20,2,false);
        QCOMPARE(alarm.count(),0);
        standalone.setReading(20,2,true);
        standalone.setReading(18,2,true);
        QCOMPARE(alarm.count(),1);
        standalone.setReading(21,2,true);
        standalone.setReading(20,2,true);
        QCOMPARE(alarm.count(),2);
        standalone.setReading(-1,2,true);
        QVERIFY(!standalone.warningActive());
    }
    void drivingTelemetryUsesFreshDistanceBroadcasts(){
        const auto frame=QByteArray::fromHex("004b0000fa000000"); // 19,200 m total, 250 m trip.
        auto *trip=window->findChild<QLabel *>("tripTelemetryLabel");
        auto *total=window->findChild<QLabel *>("totalTelemetryLabel");
        auto *speed=window->findChild<QLabel *>("speedTelemetryLabel");
        QVERIFY(trip&&total&&speed);
        QVERIFY(trip->text().endsWith("—"));
        QVERIFY(speed->text().endsWith("—"));
        auto *observer=control->findChild<CanObserver *>();
        observer->dataFrame(0x1c300304,frame);
        QVERIFY(trip->text().endsWith(QLocale().toString(.25,'f',2)));
        QVERIFY(total->text().endsWith(QLocale().toString(19.2,'f',1)));
        QVERIFY(speed->text().endsWith("—"));
        QVERIFY(trip->mapTo(window.get(),QPoint()).y()>=pad->mapTo(window.get(),QPoint(0,pad->height())).y());
        QTest::keyClick(window.get(),Qt::Key_M);
        QVERIFY(!trip->isVisible());
        control->systemPowerOffRequested();
        QVERIFY(total->text().endsWith("—"));
        QCOMPARE(control->canTxCount(),QString("0"));

        DrivingTelemetry samples;
        const auto id=rnet::qt::rnetDistanceBroadcastId;
        const auto plusThreeMetres=QByteArray::fromHex("034b0000fd000000");
        QVERIFY(samples.receive(id,frame,0));
        QVERIFY(samples.receive(0x1c300304,plusThreeMetres,2000));
        QCOMPARE(samples.current(2000).totalMetres,19200u);
        QCOMPARE(samples.current(3000).totalMetres,19203u);
        QVERIFY(samples.receive(id,frame.left(7),3200));
        QCOMPARE(samples.current(3200).totalMetres,19203u);
        QVERIFY(!samples.receive(0x1c300305,frame,3500));
        QVERIFY(!samples.current(5000).valid);
    }
    void drivingSpeedUsesLocalCalibration(){
        const double factor=2.0/42;
        QSettings().setValue("bgm/canSpeedKmhPerCount",factor);
        window.reset();
        window=std::make_unique<AttendantWindow>(control.get());
        window->show();
        auto *speed=window->findChild<QLabel *>("speedTelemetryLabel");
        auto *observer=control->findChild<CanObserver *>();
        QVERIFY(speed&&observer);
        QVERIFY(speed->text().endsWith("—"));
        observer->dataFrame(0x140c0301,QByteArray::fromHex("2a00"));
        QVERIFY(speed->text().endsWith(QLocale().toString(2.0,'f',1)));
        observer->dataFrame(0x140c0301,QByteArray::fromHex("0000"));
        QVERIFY(speed->text().endsWith(QLocale().toString(0.0,'f',1)));
        control->systemPowerOffRequested();
        QVERIFY(speed->text().endsWith("—"));
        QCOMPARE(control->canTxCount(),QString("0"));

        DrivingTelemetry samples;
        QVERIFY(samples.receive(0x140c0301,QByteArray::fromHex("d6ff"),100));
        QCOMPARE(samples.speedKmh(100,factor).value_or(-1),2.0);
        QVERIFY(!samples.speedKmh(100,0));
        QVERIFY(!samples.speedKmh(1100,factor));
        QVERIFY(samples.receive(0x140c0301,QByteArray::fromHex("2a"),1200));
        QVERIFY(!samples.speedKmh(1200,factor));
    }
    void speedRestrictionIndicatorFollowsCapturedCanPair(){
        auto *indicator=window->findChild<QLabel *>("speedRestrictionLabel");
        auto *observer=control->findChild<CanObserver *>();
        QVERIFY(indicator&&observer);
        const auto status=QByteArray::fromHex("82");
        const auto restricted=QByteArray::fromHex("29");
        const auto released=QByteArray::fromHex("64");
        const auto clear=QByteArray::fromHex("c2");

        control->setInputLimit(41);
        observer->dataFrame(0x14300301,restricted);
        QVERIFY(!indicator->isVisible());
        observer->dataFrame(0x0c140400,status);
        QVERIFY(!indicator->isVisible());
        observer->dataFrame(0x14300301,restricted);
        QVERIFY(indicator->isVisible());
        QVERIFY(!indicator->pixmap().isNull());
        QTest::keyClick(window.get(),Qt::Key_M);
        QCOMPARE(control->modeNumber(),2);
        QVERIFY(indicator->isVisible());
        observer->dataFrame(0x0c140400,clear);
        observer->dataFrame(0x14300301,released);
        QVERIFY(!indicator->isVisible());
        observer->dataFrame(0x0c140400,status);
        observer->dataFrame(0x14300301,restricted);
        QVERIFY(indicator->isVisible());
        control->systemPowerOffRequested();
        QVERIFY(!indicator->isVisible());
        QCOMPARE(control->canTxCount(),QString("0"));

        DrivingTelemetry samples;
        samples.receive(0x0c140400,status,0);
        QVERIFY(!samples.receive(0x14300301,restricted,101));
        samples.receive(0x0c140400,status,1000);
        QVERIFY(samples.receive(0x14300301,restricted,1001));
        samples.receive(0x0c140400,status,2000);
        QVERIFY(samples.speedRestricted(4999));
        QVERIFY(!samples.speedRestricted(5000));
        samples.receive(0x0c140400,status,5001);
        QVERIFY(!samples.speedRestricted(5001));
        QVERIFY(samples.receive(0x14300301,restricted,5002));
        QVERIFY(samples.receive(0x14300301,released,5003));
        QVERIFY(!samples.speedRestricted(5003));
    }
    void seatingCursorSelectionSurvivesDisablingTheFocusedButton(){
        SeatPanel panel;panel.setAxisDisplays({{"32",36},{"33",1}});panel.setSelection(SeatAxis::Lift,1);
        panel.setInputActive(true);panel.show();panel.activateWindow();QVERIFY(QTest::qWaitForWindowActive(&panel));
        auto *up=panel.findChild<QPushButton *>("seatUpButton");up->setFocus();QCOMPARE(QApplication::focusWidget(),up);
        QSignalSpy input(&panel,&SeatPanel::inputRequested);
        QTest::keyPress(up,Qt::Key_Right);QVERIFY(!input.isEmpty());
        QCOMPARE(input.last()[0].toDouble(),100.0);QCOMPARE(input.last()[1].toDouble(),0.0);
        QVERIFY(!panel.findChild<QPushButton *>("seatNextButton")->isEnabled());
        QTest::qWait(100);QCOMPARE(input.last()[0].toDouble(),100.0);
        QTest::keyRelease(&panel,Qt::Key_Right);
        panel.setSelection(SeatAxis::Backrest,2);QTRY_VERIFY(panel.findChild<QPushButton *>("seatNextButton")->isEnabled());
        QCOMPARE(input.last()[0].toDouble(),0.0);QCOMPARE(input.last()[1].toDouble(),0.0);
    }
    void completeGuiSceneRendersAndRetainsControls(){
        auto *scene=window->findChild<SeatScene3D *>("completeGuiScene3D");
        if(!scene)QSKIP("Run with RNET_GUI3D=1 on a graphics-capable platform");
        QSettings().setValue("bgm/canSpeedKmhPerCount",2.0/42);
        window.reset();
        window=std::make_unique<AttendantWindow>(control.get());
        window->show();window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));
        window->syncApplicationActive();
        scene=window->findChild<SeatScene3D *>("completeGuiScene3D");
        QVERIFY(scene);
        QTranslator previewTranslation;
        if(qEnvironmentVariable("ATTENDANT_GUI3D_LANGUAGE")=="de_DE") {
            QVERIFY(previewTranslation.load(QString::fromUtf8(WIDGET_TEST_TRANSLATIONS)));
            qApp->installTranslator(&previewTranslation);
        }
        QVERIFY(scene->testAttribute(Qt::WA_TransparentForMouseEvents));
        QTemporaryDir images;QSignalSpy saved(window.get(),&AttendantWindow::screenshotSaved);
        QTest::qWait(1200);
        auto *observer=control->findChild<CanObserver *>();
        observer->dataFrame(BatteryStatus::frameId,QByteArray::fromHex("32"));
        take();QVERIFY(control->attendantControl());control->setAxes(0,0);
        observer->dataFrame(rnet::qt::rnetDistanceBroadcastId,QByteArray::fromHex("034b0000fd000000"));
        QCOMPARE(control->drivingDistance().totalMetres,19203u);
        observer->dataFrame(0x140c0301,QByteArray::fromHex("2a00"));
        QTest::qWait(350);
        window->captureScreenshot(images.filePath("drive.png"));
        QTRY_COMPARE_WITH_TIMEOUT(saved.size(),1,5000);QVERIFY(saved.takeFirst().first().toBool());
        const QImage drive(images.filePath("drive.png"));QVERIFY(!drive.isNull());
        QCOMPARE(drive.pixelColor(3,3),QColor("#edf2f7"));
        QCOMPARE(drive.pixelColor(drive.width()-4,drive.height()-4),QColor("#edf2f7"));
        QVERIFY(scene->model()->parent()->findChild<Qt3DCore::QEntity *>("completeGuiSurface"));
        QVERIFY(control->attendantControl());
        QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),2);
        QTest::qWait(150);
        window->captureScreenshot(images.filePath("seat.png"));
        QTRY_COMPARE_WITH_TIMEOUT(saved.size(),1,5000);QVERIFY(saved.takeFirst().first().toBool());
        const QImage seat(images.filePath("seat.png"));QVERIFY(!seat.isNull());QVERIFY(seat!=drive);
        const auto output=qEnvironmentVariable("ATTENDANT_GUI3D_SCREENSHOTS");
        if(!output.isEmpty()) {
            QVERIFY(QDir().mkpath(output));QVERIFY(drive.save(output+"/drive.png"));QVERIFY(seat.save(output+"/seat.png"));
        }
        window->resize(520,650);QTest::qWait(150);
        QCOMPARE(scene->geometry(),window->rect());
        QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),1);
    }
    void cjsmSoftkeysAndDesignerLayout(){
        int visible=0;for(auto *button:window->findChildren<QPushButton *>())visible+=button->isVisible();
        QCOMPARE(visible,10);
        QCOMPARE(window->findChildren<CjsmSoftkey *>().size(),4);
        QVERIFY(button("softkey1")->mapTo(window.get(),QPoint()).x()<pad->mapTo(window.get(),QPoint()).x());
        QVERIFY(button("softkey3")->mapTo(window.get(),QPoint()).x()>pad->mapTo(window.get(),QPoint()).x());
        auto *frame=window->findChild<QWidget *>("displayFrame");
        QCOMPARE(button("softkey1")->mapTo(window.get(),QPoint()).y(),frame->mapTo(window.get(),QPoint()).y());
        QCOMPARE(button("softkey2")->mapTo(window.get(),QPoint(0,button("softkey2")->height())).y(),frame->mapTo(window.get(),QPoint(0,frame->height())).y());
        QVERIFY(qAbs(button("softkey1")->height()-button("softkey2")->height())<=1);
        QVERIFY(qobject_cast<QGraphicsView *>(pad));
        window->resize(window->minimumSize());QTest::qWait(20);
        for(auto *child:{static_cast<QWidget *>(pad),static_cast<QWidget *>(button("speedButton"))}) {
            const QRect bounds(child->mapTo(window.get(),QPoint()),child->size());
            QVERIFY(window->rect().contains(bounds));
        }
    }
    void drivingAndSeatingKeepTheSameWindowAndPanelGeometry(){
        take();
        for(const auto size:{window->minimumSize(),QSize(520,550)}) {
            window->resize(size);QTest::qWait(20);
            const auto before=window->size(),minimum=window->minimumSize();
            auto *frame=window->findChild<QWidget *>("displayFrame");const auto display=frame->geometry();
            QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),2);QTest::qWait(20);
            QCOMPARE(window->size(),before);QCOMPARE(window->minimumSize(),minimum);QCOMPARE(frame->geometry(),display);
            QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),1);QTest::qWait(20);
            QCOMPARE(window->size(),before);QCOMPARE(window->minimumSize(),minimum);QCOMPARE(frame->geometry(),display);
        }
    }
    void softkeyShortHoldAndCancellationAreExclusive(){
        CjsmSoftkey key;key.configure(59,64,300,"Lights","Settings",false);key.show();key.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&key));QSignalSpy calls(&key,&CjsmSoftkey::functionRequested);
        QTest::mouseClick(&key,Qt::LeftButton);QCOMPARE(calls.size(),1);QCOMPARE(calls.takeFirst()[0].toInt(),59);
        QTest::mousePress(&key,Qt::LeftButton);QTest::qWait(150);
        key.configure(59,64,300,"Lights","Settings",false); // Frequent status refresh must not restart the hold.
        QTRY_COMPARE_WITH_TIMEOUT(calls.size(),1,600);QCOMPARE(calls[0][0].toInt(),64);
        QTest::mouseRelease(&key,Qt::LeftButton);QCOMPARE(calls.size(),1);calls.clear();
        QTest::mousePress(&key,Qt::LeftButton);key.configure(60,64,300,"Left","Settings",false);
        QTest::mouseRelease(&key,Qt::LeftButton);QTest::qWait(350);QCOMPARE(calls.size(),0);
        for(int reason=0;reason<3;++reason){
            key.setEnabled(true);key.show();QTest::mousePress(&key,Qt::LeftButton);
            if(reason==0)key.setEnabled(false);else if(reason==1)key.hide();else {QEvent lost(QEvent::WindowDeactivate);QApplication::sendEvent(&key,&lost);}
            QTest::qWait(350);QTest::mouseRelease(&key,Qt::LeftButton);QCOMPARE(calls.size(),0);
        }
    }
    void cjsmSoftkeysUseReadConfigurationAndExplicitSpeedDirections(){
        auto labels=QJsonObject{{"schema",2},{"modes",QJsonObject()},{"profiles",QJsonObject()},{"axes",QJsonObject()},
            {"axis_displays",QJsonObject{{"32",36}}},{"softkeys",control->softkeyConfiguration()}};
        auto keys=labels["softkeys"].toObject();keys["speed_step"]=10;keys["hold_ms"]=300;labels["softkeys"]=keys;
        QVERIFY(control->setConfiguredNames(labels));take();
        QTest::mouseClick(button("softkey1"),Qt::LeftButton);QVERIFY(control->attendantControl());
        QVERIFY(!window->findChild<QDialog *>("softkeySettings"));
        QTest::mousePress(button("softkey1"),Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(window->findChild<QDialog *>("softkeySettings"),800);
        QTest::mouseRelease(button("softkey1"),Qt::LeftButton);QVERIFY(control->attendantControl());
        window->findChild<QDialog *>("softkeySettings")->close();window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));
        const int previous=control->inputLimit();QTest::mouseClick(button("speedDownButton"),Qt::LeftButton);QCOMPARE(control->inputLimit(),qMax(0,previous-10));
        QTest::mouseClick(button("speedUpButton"),Qt::LeftButton);QCOMPARE(control->inputLimit(),previous);
        QCOMPARE(control->canTxCount(),QString("0"));
    }
    void cjsmScreenshots(){
        const auto folder=qEnvironmentVariable("ATTENDANT_CJSM_SCREENSHOTS");if(folder.isEmpty())return;
        QTranslator de;QVERIFY(de.load(WIDGET_TEST_TRANSLATIONS));qApp->installTranslator(&de);
        window->resize(480,510);take();QTest::qWait(50);QVERIFY(window->grab().save(folder+"/attendant-cjsm2-drive-de.png"));
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);QTest::qWait(50);QVERIFY(window->grab().save(folder+"/attendant-cjsm2-seating-de.png"));
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);
        auto *dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);QTest::qWait(20);
        QVERIFY(dialog->grab().save(folder+"/attendant-settings-display-de.png"));
        dialog->findChild<QTabWidget *>("tabs")->setCurrentIndex(1);QTest::qWait(20);
        QVERIFY(dialog->grab().save(folder+"/attendant-settings-hotkeys-de.png"));
        auto *scroll=dialog->findChild<QScrollArea *>("hotkeysScroll");
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());QTest::qWait(20);
        QVERIFY(dialog->grab().save(folder+"/attendant-settings-hotkeys-seating-de.png"));
        dialog->findChild<QTabWidget *>("tabs")->setCurrentIndex(3);QTest::qWait(20);
        QVERIFY(dialog->grab().save(folder+"/attendant-settings-seat-labels-de.png"));dialog->close();
        qApp->removeTranslator(&de);
    }
    void preferencesPersistGeometryHotkeysAndLayout(){
        QVERIFY(window->width()<600);QVERIFY(window->height()<600);
        window->resize(520,550);window->move(90,80);QTest::qWait(30);
        const auto expectedSize=window->size();const auto expectedPosition=window->pos();
        window->hide();QVERIFY(!QSettings().value("bgm/windowGeometry").toByteArray().isEmpty());
        window.reset();window=std::make_unique<AttendantWindow>(control.get());window->show();window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QCOMPARE(window->size(),expectedSize);QCOMPARE(window->pos(),expectedPosition);
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);
        auto *dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);
        QCOMPARE(dialog->findChild<QTabWidget *>("tabs")->count(),4);
        dialog->findChild<QCheckBox *>("softkeysCheck")->setChecked(false);
        dialog->findChild<QCheckBox *>("diagnosticsCheck")->setChecked(true);
        auto *mode=dialog->findChild<QKeySequenceEdit *>("hotkey4");mode->setKeySequence(QKeySequence("F8"));
        auto *buttons=dialog->findChild<QDialogButtonBox *>("buttons");QVERIFY(!buttons->button(QDialogButtonBox::Save)->isEnabled());
        mode->setKeySequence(QKeySequence(Qt::Key_Left));QVERIFY(!buttons->button(QDialogButtonBox::Save)->isEnabled());
        mode->setKeySequence(QKeySequence("F7"));QVERIFY(buttons->button(QDialogButtonBox::Save)->isEnabled());
        QTest::mouseClick(buttons->button(QDialogButtonBox::Save),Qt::LeftButton);QTest::qWait(20);
        QVERIFY(button("softkey1")->isHidden());QVERIFY(window->findChild<QLabel *>("axesLabel")->isVisible());
        window.reset();window=std::make_unique<AttendantWindow>(control.get());window->show();window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QVERIFY(button("softkey1")->isHidden());take();
        QTest::keyClick(window.get(),Qt::Key_F6);QCOMPARE(control->modeNumber(),1);
        QTest::keyClick(window.get(),Qt::Key_F7);QCOMPARE(control->modeNumber(),2);QCOMPARE(control->canTxCount(),QString("0"));
    }
    void matchingHotkeysUnderlineExistingTextInsteadOfAppending(){
        const auto mode=hotkeyLabel("MODE","M");QCOMPARE(mode.text,QString("MODE"));QCOMPARE(mode.underlineStart,0);QCOMPARE(mode.underlineLength,1);
        const auto speed=hotkeyLabel("Speed 20%","S");QCOMPARE(speed.text,QString("Speed 20%"));QCOMPARE(speed.underlineLength,1);
        const auto next=hotkeyLabel("Weiter",QString::fromUtf8("→"));QCOMPARE(next.text,QString::fromUtf8("Weiter →"));QCOMPARE(next.underlineStart,7);
        const auto takeover=hotkeyLabel("Übernehmen","F8");QCOMPARE(takeover.text,QString("Übernehmen F8"));QCOMPARE(takeover.underlineLength,2);
        const auto minus=hotkeyLabel(QString::fromUtf8("−"),"-");QCOMPARE(minus.text,QString::fromUtf8("−"));QCOMPARE(minus.underlineLength,1);
        const auto chord=hotkeyLabel("Mode","Ctrl+M");QCOMPARE(chord.text,QString("Mode"));QCOMPARE(chord.underlineLength,1);
        const auto empty=hotkeyLabel("Mode",{});QCOMPARE(empty.text,QString("Mode"));QCOMPARE(empty.underlineLength,0);
    }
    void allActionHotkeysHaveHintsAndSeatBindingsAreConfigurable(){
        QCOMPARE(button("profileButton")->accessibleDescription(),QString("M"));
        QVERIFY(button("profileButton")->shortcut().isEmpty()); // Hint must not create Alt+M.
        QCOMPARE(button("softkey1")->accessibleDescription(),QString("F1"));
        take();QTest::keyClick(window.get(),Qt::Key_M,Qt::ControlModifier);QCOMPARE(control->modeNumber(),1);
        QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),2);
        QCOMPARE(button("seatNextButton")->accessibleDescription(),QString::fromUtf8("→"));
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);
        auto *dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);
        QCOMPARE(dialog->findChildren<QKeySequenceEdit *>().size(),16);
        dialog->findChild<QKeySequenceEdit *>("hotkey13")->setKeySequence(QKeySequence("Ctrl+J"));
        dialog->findChild<QDialogButtonBox *>("buttons")->button(QDialogButtonBox::Save)->click();
        window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QTest::keyClick(window.get(),Qt::Key_Up);QCOMPARE(control->inputY(),0);
        QTest::keyPress(window.get(),Qt::Key_J,Qt::ControlModifier);QCOMPARE(control->inputY(),100);
        QTest::keyRelease(window.get(),Qt::Key_Control);QTest::keyRelease(window.get(),Qt::Key_J);QCOMPARE(control->inputY(),0);
        QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),1);
        QTest::keyClick(window.get(),Qt::Key_Up);QCOMPARE(control->inputY(),0);
        QTest::keyPress(window.get(),Qt::Key_J,Qt::ControlModifier);QCOMPARE(control->inputY(),10);
        QTest::keyRelease(window.get(),Qt::Key_Control);QTest::keyRelease(window.get(),Qt::Key_J);QCOMPARE(control->inputY(),0);
        QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),2);
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);
        dialog->findChild<QCheckBox *>("hotkeysCheck")->setChecked(false);
        dialog->findChild<QDialogButtonBox *>("buttons")->button(QDialogButtonBox::Save)->click();
        window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QTest::keyClick(window.get(),Qt::Key_M);QCOMPARE(control->modeNumber(),2);
        QTest::keyPress(window.get(),Qt::Key_J,Qt::ControlModifier);QCOMPARE(control->inputY(),0);QTest::keyRelease(window.get(),Qt::Key_J,Qt::ControlModifier);
        QVERIFY(button("seatUpButton")->accessibleDescription().isEmpty());QVERIFY(button("softkey1")->accessibleDescription().isEmpty());
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);QCOMPARE(control->modeNumber(),1);
        QTest::keyPress(window.get(),Qt::Key_J,Qt::ControlModifier);QCOMPARE(control->inputY(),0);QTest::keyRelease(window.get(),Qt::Key_J,Qt::ControlModifier);
    }
    void legacyHotkeysMigrateWithoutLosingCustomBindings(){
        window.reset();QSettings settings;
        settings.setValue("bgm/ui/hotkeys",QStringList{"S","F2","F3","F4","F6","F8","+","-","F9","Esc","Ctrl+,"});
        window=std::make_unique<AttendantWindow>(control.get());window->show();window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);auto *dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);
        QCOMPARE(dialog->findChildren<QKeySequenceEdit *>().size(),16);
        QCOMPARE(dialog->findChild<QKeySequenceEdit *>("hotkey0")->keySequence(),QKeySequence("S"));
        QCOMPARE(dialog->findChild<QKeySequenceEdit *>("hotkey4")->keySequence(),QKeySequence("M"));
        QCOMPARE(dialog->findChild<QKeySequenceEdit *>("hotkey12")->keySequence(),QKeySequence(Qt::Key_Right));
        QVERIFY(dialog->findChild<QKeySequenceEdit *>("hotkey15")->keySequence().isEmpty());
        dialog->close();
    }
    void hotkeysRespectHoldFocusAndDialogEditing(){
        QTest::keyClick(window.get(),Qt::Key_F8);QVERIFY(control->attendantControl());
        const auto previous=control->inputLimit();QTest::keyClick(window.get(),Qt::Key_Plus,Qt::ControlModifier);QCOMPARE(control->inputLimit(),previous);
        QTest::keyClick(window.get(),Qt::Key_Plus);QVERIFY(control->inputLimit()>previous);
        QTest::keyClick(window.get(),Qt::Key_Minus);QCOMPARE(control->inputLimit(),previous);
        QSignalSpy calls(window->findChild<CjsmSoftkey *>("softkey1"),&CjsmSoftkey::functionRequested);
        QTest::keyClick(window.get(),Qt::Key_F1);QCOMPARE(calls.size(),1);QCOMPARE(calls.takeFirst()[0].toInt(),62);
        QTest::keyPress(window.get(),Qt::Key_F1);
        QKeyEvent repeated(QEvent::KeyPress,Qt::Key_F1,Qt::NoModifier,{},true);QApplication::sendEvent(window.get(),&repeated);
        QTest::keyRelease(window.get(),Qt::Key_F1);QCOMPARE(calls.size(),1);calls.clear();
        QTest::keyPress(window.get(),Qt::Key_F1);
        QTRY_VERIFY_WITH_TIMEOUT(window->findChild<QDialog *>("softkeySettings"),1600);
        QCOMPARE(calls.size(),1);QCOMPARE(calls.takeFirst()[0].toInt(),64);
        auto *dialog=window->findChild<QDialog *>("softkeySettings");
        QTest::keyRelease(dialog,Qt::Key_F1);QTest::keyClick(dialog,Qt::Key_F8);QVERIFY(control->attendantControl());
        dialog->close();window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QTest::keyPress(window.get(),Qt::Key_F1);window->hide();QTest::keyRelease(window.get(),Qt::Key_F1);QTest::qWait(1100);QCOMPARE(calls.size(),0);
        window->show();window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        pad=window->findChild<JoystickView *>("joystickPad");press();move(70,50);QVERIFY(control->outputX()>0);
        QTest::keyClick(window.get(),Qt::Key_Escape);QCOMPARE(control->outputX(),0);QVERIFY(control->attendantControl());
        QTest::qWait(100);QCOMPARE(control->outputX(),0);release();
        QTest::keyClick(window.get(),Qt::Key_F9);QVERIFY(control->controlSuspended());QVERIFY(!control->attendantControl());
        QTest::keyClick(window.get(),Qt::Key_F9);QVERIFY(!control->controlSuspended());QVERIFY(!control->attendantControl());
    }
    void optionalPdfChairKeepsFootSidesAndOmitsPrintedTelemetry(){
        auto *view=window->findChild<SeatView *>();QVERIFY(view);
        if(!view->referenceArtworkLoaded())QSKIP("Optional local PDF artwork is not installed");
        QVERIFY(view->sceneRect().top()>15); // Printed battery strip is outside the display scene.
        double left=0,right=0;
        for(unsigned mask:{16u,8u}) {
            view->setDisplay(mask);
            for(auto *item:view->scene()->items()) {
                QVERIFY(!dynamic_cast<QGraphicsPixmapItem *>(item));
                auto *part=dynamic_cast<QGraphicsPathItem *>(item);
                if(!part||!part->data(2).toBool())continue;
                const unsigned bit=part->data(0).toUInt();if(bit!=8&&bit!=16)continue;
                const auto color=part->brush().color();
                const bool gold=color.red()>150&&color.green()>140&&color.blue()<135;
                QCOMPARE(gold,bit==mask);
                QVERIFY(!part->path().isEmpty());
                if(bit==mask){if(bit==16)left=part->sceneBoundingRect().center().x();else right=part->sceneBoundingRect().center().x();}
            }
        }
        QVERIFY(right<left);
    }
    void malformedReferenceVectorsKeepTheFallbackDrawing(){
        SeatView view;QTemporaryDir folder;QVERIFY(folder.isValid());
        QFile file(folder.filePath("seating-vectors.json"));QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{\"version\":1,\"layers\":[{\"mask\":8,\"gray\":\"#aaaaaa\",\"yellow\":\"#eeee22\",\"commands\":[[\"M\",20,140],[\"INVALID\",10,10]]}]}");file.close();
        QVERIFY(!view.loadReferenceArtwork(folder.path()));QVERIFY(!view.referenceArtworkLoaded());
        view.setDisplay(8);unsigned highlighted=0;
        for(auto *item:view.scene()->items())if(item->isVisible()&&item->data(1).toBool())highlighted|=item->data(0).toUInt();
        QCOMPARE(highlighted,8u);
    }
    void referenceFootrestsStayParallelAndShowUpDownArrows(){
        auto *view=window->findChild<SeatView *>();QVERIFY(view);
        if(!view->referenceArtworkLoaded())QSKIP("Optional local PDF artwork is not installed");
        QList<QGraphicsPathItem *> left,right;QGraphicsPathItem *leftArrow=nullptr,*rightArrow=nullptr;
        for(auto *item:view->scene()->items())if(auto *part=dynamic_cast<QGraphicsPathItem *>(item)) {
            const auto name=part->data(3).toString();
            if(name=="left-footrest")left.append(part);
            if(name=="right-footrest")right.append(part);
            if(name=="left-footrest-arrow")leftArrow=part;
            if(name=="right-footrest-arrow")rightArrow=part;
        }
        QCOMPARE(left.size(),3);QCOMPARE(right.size(),3);QVERIFY(leftArrow);QVERIFY(rightArrow);
        for(auto *arrow:{leftArrow,rightArrow})
            QVERIFY(arrow->sceneBoundingRect().height()>2*arrow->sceneBoundingRect().width());
        for(int layer=0;layer<left.size();++layer) {
            const auto a=left[layer]->path(),b=right[layer]->path();QCOMPARE(a.elementCount(),b.elementCount());
            for(int i=0;i<a.elementCount();++i) {
                QCOMPARE(a.elementAt(i).type,b.elementAt(i).type);
                QVERIFY(qAbs(a.elementAt(i).x-b.elementAt(i).x-30)<0.001);
                QVERIFY(qAbs(a.elementAt(i).y-b.elementAt(i).y-6)<0.001);
            }
        }
        for(unsigned mask:{0u,8u,16u,24u}) {
            view->setDisplay(mask);
            QCOMPARE(leftArrow->isVisible(),bool(mask&16));QCOMPARE(rightArrow->isVisible(),bool(mask&8));
            QVERIFY(view->sceneRect().contains(leftArrow->sceneBoundingRect()));
            QVERIFY(view->sceneRect().contains(rightArrow->sceneBoundingRect()));
        }
    }
    void referenceLegrestAndLengthUseDifferentMovementSymbols(){
        SeatPanel panel;panel.setAxisDisplays({{"35",24},{"45",24},{"46",16},{"47",8}});
        if(!panel.loadReferenceArtwork())QSKIP("Optional local PDF artwork is not installed");
        auto *view=panel.findChild<SeatView *>();QVERIFY(view);
        auto arrows=[&] {
            QSet<QString> names;
            for(auto *item:view->scene()->items())if(item->isVisible()&&item->data(3).toString().endsWith("arrow"))
                names.insert(item->data(3).toString());
            return names;
        };
        panel.setSelection(SeatAxis::Legrest);
        QCOMPARE(arrows(),(QSet<QString>{"left-legrest-arrow","right-legrest-arrow"}));
        panel.setSelection(SeatAxis::LegLength);
        QCOMPARE(arrows(),(QSet<QString>{"left-legrest-arrow","right-legrest-arrow","leg-length-arrow"}));
        panel.setSelection(SeatAxis::LeftFootplate);
        QCOMPARE(arrows(),(QSet<QString>{"left-footrest-arrow"}));
        panel.setSelection(SeatAxis::RightFootplate);
        QCOMPARE(arrows(),(QSet<QString>{"right-footrest-arrow"}));
    }
    void icsCaptionUsesConfiguredTextAndNeutralOptionFallback(){
        QJsonObject labels{{"schema",2},{"modes",QJsonObject()},{"profiles",QJsonObject()},{"axes",QJsonObject()},
            {"seating_family","ics"},{"ics_icon_order",QJsonObject{{"45",1}}},{"axis_displays",QJsonObject()}};
        QVERIFY(control->setConfiguredNames(labels));QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        QTest::mouseClick(button("seatNextButton"),Qt::LeftButton);QTRY_VERIFY(button("seatNextButton")->isEnabled());
        QCOMPARE(window->findChild<QLabel *>("seatNameLabel")->text(),QString("Option 2"));
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);
        auto *dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);
        dialog->findChild<QLineEdit *>("seatLabel45")->setText("My leg length");
        dialog->findChild<QDialogButtonBox *>("buttons")->button(QDialogButtonBox::Save)->click();
        QCOMPARE(window->findChild<QLabel *>("seatNameLabel")->text(),QString("My leg length"));
        window.reset();window=std::make_unique<AttendantWindow>(control.get());window->show();window->activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QCOMPARE(window->findChild<QLabel *>("seatNameLabel")->text(),QString("My leg length"));
        QTest::mouseClick(button("menuButton"),Qt::LeftButton);
        dialog=window->findChild<QDialog *>("softkeySettings");QVERIFY(dialog);
        dialog->findChild<QLineEdit *>("seatLabel45")->clear();
        dialog->findChild<QDialogButtonBox *>("buttons")->button(QDialogButtonBox::Save)->click();
        QCOMPARE(window->findChild<QLabel *>("seatNameLabel")->text(),QString("Option 2"));
        labels["axes"]=QJsonObject{{"45","Text from actual configuration"}};QVERIFY(control->setConfiguredNames(labels));
        QCOMPARE(window->findChild<QLabel *>("seatNameLabel")->text(),QString("Text from actual configuration"));
    }
    void bleFailureIsVisibleWithoutReplacingCanState(){
        take();QVERIFY(control->attendantControl());
        const auto can=window->findChild<QLabel *>("controlStatus")->text();
        const auto detail=window->findChild<QLabel *>("detailLabel")->text();
        auto *ble=window->findChild<QLabel *>("bleStatusLabel");QVERIFY(ble);QVERIFY(ble->isVisible());
        QCOMPARE(ble->text(),QString("Remote: off"));
        window->setBleStatus("BLE advertising failed: adapter cannot combine roles",true);
        QVERIFY(ble->isVisible());QCOMPARE(window->findChild<QLabel *>("controlStatus")->text(),can);
        QCOMPARE(window->findChild<QLabel *>("detailLabel")->text(),detail);QVERIFY(control->attendantControl());
        control->setAxes(0,0);QCOMPARE(ble->text(),QString("BLE advertising failed: adapter cannot combine roles"));
        const auto screenshot=qEnvironmentVariable("ATTENDANT_BLE_SCREENSHOT");
        if(!screenshot.isEmpty())QVERIFY(window->grab().save(screenshot));
        window->setBleStatus({});QCOMPARE(ble->text(),QString("Remote: off"));QVERIFY(control->attendantControl());
        QCOMPARE(control->canTxCount(),QString("0"));
    }
    void bleCheckboxRequestsToggleAndShowsRemoteStateInBothModes(){
        auto *enable=window->findChild<QCheckBox *>("enableBleCheck");
        auto *status=window->findChild<QLabel *>("bleStatusLabel");
        QVERIFY(enable&&status&&enable->isVisible()&&status->isVisible());
        QVERIFY(!enable->isChecked());
        QSignalSpy requests(window.get(),&AttendantWindow::bleEnabledRequested);
        enable->click();
        QCOMPARE(requests.size(),1);
        QCOMPARE(requests.takeFirst().first().toBool(),true);
        window->setBleEnabled(true);
        QVERIFY(requests.isEmpty());
        window->setBleStatus("BLE remote authenticated");
        QCOMPARE(status->text(),QString("BLE remote authenticated"));
        QTest::keyClick(window.get(),Qt::Key_M);
        QCOMPARE(control->modeNumber(),2);
        QVERIFY(enable->isVisible()&&status->isVisible());
        QVERIFY(control->beginRemoteInput());
        QCOMPARE(status->text(),QString("Remote: active"));
        enable->click();
        QCOMPARE(requests.size(),1);
        QCOMPARE(requests.takeFirst().first().toBool(),false);
        control->endRemoteInput();
        window->setBleStatus({});
        QCOMPARE(status->text(),QString("Remote: off"));
        QVERIFY(!enable->isChecked());
        QCOMPARE(control->canTxCount(),QString("0"));
    }
    void takeoverAndReturn(){
        take();QVERIFY(control->attendantControl());QVERIFY(control->held());
        control->setAxes(60,0);QVERIFY(control->outputX()>0);
        take();QVERIFY(!control->attendantControl());QCOMPARE(control->outputX(),0);QCOMPARE(control->outputY(),0);
    }
    void mouseReleaseAndSpeedRearm(){
        take();press();move(0,60);QVERIFY(control->outputY()>0);
        release();QCOMPARE(control->outputY(),0);
        control->setAxes(0,80);QTest::mouseClick(button("speedButton"),Qt::LeftButton);
        QCOMPARE(control->outputY(),0);control->setAxes(0,0);control->setAxes(0,50);QVERIFY(control->outputY()>0);
    }
    void mouseMustStartInsideTheVisibleJoystickCircle(){
        take();
        for(const auto size:{QSize(480,510),QSize(800,550),QSize(480,800)}) {
            window->resize(size);QTest::qWait(20);
            for(const auto &outside:{QPointF(0,140),QPointF(140,0),QPointF(110,110),QPointF(-110,-110)}) {
                const auto where=point(outside.x(),outside.y());QVERIFY(pad->viewport()->rect().contains(where));
                QTest::mousePress(pad->viewport(),Qt::LeftButton,Qt::NoModifier,where);
                QCOMPARE(control->inputX(),0);QCOMPARE(control->inputY(),0);
                QCOMPARE(control->outputX(),0);QCOMPARE(control->outputY(),0);
                move(0,70);QTest::qWait(60);
                QCOMPARE(control->outputX(),0);QCOMPARE(control->outputY(),0);
                release();
            }
            // The ring between full output (100) and the drawn boundary (128)
            // is still inside the visible disk and must remain usable.
            QTest::mousePress(pad->viewport(),Qt::LeftButton,Qt::NoModifier,point(0,120));
            QVERIFY(control->outputY()>0);release();QCOMPARE(control->outputY(),0);
        }
    }
    void touchMustStartInsideTheVisibleJoystickCircle(){
        take();auto *device=QTest::createTouchDevice();auto *viewport=pad->viewport();
        for(const auto size:{QSize(480,510),QSize(800,550)}) {
            window->resize(size);QTest::qWait(20);
            QTest::touchEvent(viewport,device).press(0,point(110,110),viewport);QTest::qWait(30);
            QCOMPARE(control->inputX(),0);QCOMPARE(control->inputY(),0);
            QTest::touchEvent(viewport,device).move(0,point(0,70),viewport);QTest::qWait(60);
            QCOMPARE(control->outputX(),0);QCOMPARE(control->outputY(),0);
            QTest::touchEvent(viewport,device).release(0,point(0,70),viewport);
            QTest::touchEvent(viewport,device).press(0,point(0,120),viewport);QTRY_VERIFY(control->outputY()>0);
            QTest::touchEvent(viewport,device).release(0,point(0,120),viewport);QTRY_COMPARE(control->outputY(),0);
        }
    }
    void rejectedMouseCannotBorrowActiveTouch(){
        take();
        auto *viewport=pad->viewport();
        auto *device=QTest::createTouchDevice();
        const auto mouse=[&](QEvent::Type type,const QPoint &position,Qt::MouseButton button,Qt::MouseButtons buttons){
            QMouseEvent event(type,position,viewport->mapToGlobal(position),button,buttons,Qt::NoModifier);
            QApplication::sendEvent(viewport,&event);
        };
        mouse(QEvent::MouseButtonPress,point(110,110),Qt::LeftButton,Qt::LeftButton);
        QTest::touchEvent(viewport,device).press(0,point(0,0),viewport);
        mouse(QEvent::MouseMove,point(0,70),Qt::NoButton,Qt::LeftButton);
        QCOMPARE(control->outputY(),0);
        QTest::touchEvent(viewport,device).move(0,point(0,60),viewport);
        QTRY_VERIFY(control->outputY()>0);
        const auto touchOutput=control->outputY();
        mouse(QEvent::MouseButtonRelease,point(0,70),Qt::LeftButton,Qt::NoButton);
        QCOMPARE(control->outputY(),touchOutput);
        QTest::touchEvent(viewport,device).release(0,point(0,60),viewport);
        QTRY_COMPARE(control->outputY(),0);
    }
    void heldPointerAndNeutralStayFresh(){
        take();QTest::qWait(350);QVERIFY(control->attendantControl());
        press();move(0,60);QVERIFY(control->outputY()>0);
        QTest::qWait(350);QVERIFY(control->attendantControl());QVERIFY(control->outputY()>0);
        release();QCOMPARE(control->outputY(),0);
    }
    void keyboardAndProfileSpeedCycles(){
        int mode=control->modeNumber();auto *profile=button("profileButton");profile->setFocus();
        QTest::keyClick(profile,Qt::Key_Space);
        QCOMPARE(control->profile(),8);QCOMPARE(control->modeNumber(),mode%2+1);
        bool minimum=false,maximum=false;
        for(int i=0;i<6;++i){QTest::mouseClick(button("speedButton"),Qt::LeftButton);minimum|=control->inputLimit()==0;maximum|=control->inputLimit()==100;}
        QVERIFY(minimum);QVERIFY(maximum);
    }
    void axesReachFullRangeAndAreRadiallyClamped(){
        take();
        for(const auto &axes:{QPointF(125,0),QPointF(-125,0),QPointF(0,125),QPointF(0,-125),QPointF(120,120)}) {
            press();move(axes.x(),axes.y());
            QVERIFY(std::hypot(control->inputX(),control->inputY())>=98);
            QVERIFY(std::hypot(control->inputX(),control->inputY())<=100.5);
            release();QCOMPARE(control->outputX(),0);QCOMPARE(control->outputY(),0);
        }
    }
    void hiddenWindowKeepsNeutralOwnership(){
        take();control->setAxes(0,100);QVERIFY(control->outputY()>0);
        const auto mode=control->modeNumber(),speed=control->inputLimit();window->hide();
        QCOMPARE(control->outputY(),0);QTest::qWait(350);
        QVERIFY(control->attendantControl());QCOMPARE(control->modeNumber(),mode);QCOMPARE(control->inputLimit(),speed);
    }
    void focusChangeRequiresFreshGesture(){
        take();press();move(0,60);QVERIFY(control->outputY()>0);
        QWidget other;other.show();other.activateWindow();QVERIFY(QTest::qWaitForWindowActive(&other));
        QTRY_COMPARE(control->outputY(),0);QTest::qWait(350);QVERIFY(control->attendantControl());
        window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));
        QTest::qWait(100);QCOMPARE(control->outputY(),0);
        release();press();move(0,60);QVERIFY(control->outputY()>0);release();
    }
    void suspensionDiscardsHeldPointer(){
        take();press();move(0,60);QVERIFY(control->outputY()>0);
        control->setControlSuspended(true);QCOMPARE(control->outputY(),0);QVERIFY(!control->attendantControl());
        control->setControlSuspended(false);QVERIFY(!control->attendantControl());
        control->toggleDrivingControl();QVERIFY(control->attendantControl());
        QTest::qWait(100);QCOMPARE(control->outputY(),0);
        release();press();move(0,60);QVERIFY(control->outputY()>0);release();
    }
    void touchReleaseAndCancelNeutralize(){
        take();auto *device=QTest::createTouchDevice();auto *viewport=pad->viewport();
        QTest::touchEvent(viewport,device).press(0,point(0,0),viewport);
        QTest::touchEvent(viewport,device).move(0,point(0,70),viewport);
        QTRY_VERIFY(control->outputY()>0);
        QTest::touchEvent(viewport,device).release(0,point(0,70),viewport);QTRY_COMPARE(control->outputY(),0);
        QTest::touchEvent(viewport,device).press(0,point(0,70),viewport);QTRY_VERIFY(control->outputY()>0);
        QTouchEvent cancel(QEvent::TouchCancel,device);QApplication::sendEvent(viewport,&cancel);QCOMPARE(control->outputY(),0);
        QTest::touchEvent(viewport,device).release(0,point(0,70),viewport);
    }
    void secondTouchCancelsGesture(){
        take();auto *device=QTest::createTouchDevice();auto *viewport=pad->viewport();
        QTest::touchEvent(viewport,device).press(0,point(0,50),viewport);QTRY_VERIFY(control->outputY()>0);
        QTest::touchEvent(viewport,device).stationary(0).press(1,point(50,0),viewport);QTRY_COMPARE(control->outputY(),0);
        QTest::touchEvent(viewport,device).release(0,point(0,50),viewport).release(1,point(50,0),viewport);
    }
    void seatingReplacesJoystickAndCyclesMappedFunctionsWithWrap(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);QCOMPARE(control->modeNumber(),2);
        auto *panel=window->findChild<SeatPanel *>();QVERIFY(panel->isVisible());QVERIFY(!pad->isVisible());
        take();QCOMPARE(control->seatAxis(),SeatAxis::Lift);
        window->resize(window->minimumSize());QTest::qWait(20);
        for(const char *name:{"takeControlButton","profileButton","speedButton","seatPreviousButton","seatNextButton","seatUpButton","seatDownButton"}) {
            auto *child=button(name);const QRect bounds(child->mapTo(window.get(),QPoint()),child->size());
            QVERIFY(window->rect().contains(bounds));
        }
        auto *view=panel->findChild<QGraphicsView *>("seatView");auto *caption=panel->findChild<QLabel *>("seatNameLabel");
        QVERIFY(view->geometry().bottom()<caption->geometry().top());
        QVERIFY(caption->geometry().bottom()<button("seatPreviousButton")->mapTo(panel,QPoint()).y());
        const QList<SeatAxis> ordered{SeatAxis::Lift,SeatAxis::Backrest,SeatAxis::Tilt,SeatAxis::Legrest,SeatAxis::LegLength,SeatAxis::LeftFootplate,SeatAxis::RightFootplate};
        for(int i=1;i<=7;++i){
            QTest::mouseClick(button("seatNextButton"),Qt::LeftButton);
            QCOMPARE(control->seatAxis(),ordered[i%7]);QCOMPARE(control->inputX(),100);
            QCOMPARE(control->seatPictureMask(),unsigned(QList<int>{36,1,7,24,24,16,8}[i%7]));
            QTRY_COMPARE(control->inputX(),0);QCOMPARE(control->inputY(),0);
            QTRY_VERIFY(button("seatNextButton")->isEnabled());
        }
        QTest::mouseClick(button("seatPreviousButton"),Qt::LeftButton);
        QCOMPARE(control->seatAxis(),SeatAxis::RightFootplate);QTRY_COMPARE(control->inputX(),0);
        QTRY_VERIFY(button("seatPreviousButton")->isEnabled());
        for(int i=5;i>=0;--i){
            QTest::mouseClick(button("seatPreviousButton"),Qt::LeftButton);QCOMPARE(control->seatAxis(),ordered[i]);
            QTRY_VERIFY(button("seatPreviousButton")->isEnabled());
        }
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);QVERIFY(pad->isVisible());QVERIFY(!panel->isVisible());
    }
    void seatingMovementHoldReleaseAndFocus(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        for(const char *name:{"seatUpButton","seatDownButton"}) {
            auto *move=button(name);QVERIFY(move->isEnabled());QTest::mousePress(move,Qt::LeftButton);
            QCOMPARE(control->inputY(),QByteArray(name)=="seatUpButton"?100:-100);
            QTest::qWait(350);QVERIFY(control->attendantControl());QVERIFY(control->outputY()!=0);
            QTest::mouseRelease(move,Qt::LeftButton);QCOMPARE(control->inputY(),0);QCOMPARE(control->outputY(),0);
        }
        auto *move=button("seatUpButton");QTest::mousePress(move,Qt::LeftButton);QVERIFY(control->outputY()>0);
        window->hide();QCOMPARE(control->outputY(),0);QTest::qWait(350);QVERIFY(control->attendantControl());
        window->show();window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));
        QTest::qWait(100);QCOMPARE(control->outputY(),0);QTest::mouseRelease(move,Qt::LeftButton);
    }
    void seatingSuspendReturnAndModeChangeCancelHeldMovement(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        auto *move=button("seatUpButton");QTest::mousePress(move,Qt::LeftButton);QVERIFY(control->outputY()>0);
        control->setControlSuspended(true);QCOMPARE(control->outputY(),0);
        control->setControlSuspended(false);take();QTest::qWait(100);QCOMPARE(control->outputY(),0);
        QTest::mouseRelease(move,Qt::LeftButton);QTest::mousePress(move,Qt::LeftButton);QVERIFY(control->outputY()>0);
        take();QCOMPARE(control->outputY(),0);QTest::mouseRelease(move,Qt::LeftButton);
        take();QTest::mousePress(move,Qt::LeftButton);QVERIFY(control->outputY()>0);
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);QCOMPARE(control->modeNumber(),1);QCOMPARE(control->outputY(),0);
        QTest::qWait(100);QCOMPARE(control->outputY(),0);
    }
    void unknownSeatingSelectionDisablesMovementAndKeyboardReleaseStops(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        auto *panel=window->findChild<SeatPanel *>();panel->setSelection(SeatAxis::Unknown);
        QVERIFY(!button("seatUpButton")->isEnabled());QVERIFY(!button("seatDownButton")->isEnabled());
        QVERIFY(button("seatNextButton")->isEnabled());
        panel->setSelection(SeatAxis::Lift);
        auto *up=button("seatUpButton");up->setFocus();QTest::keyPress(up,Qt::Key_Space);QVERIFY(control->outputY()>0);
        QTest::keyRelease(up,Qt::Key_Space);QCOMPARE(control->outputY(),0);
    }
    void seatingTouchReleaseAndSelectionPulseHideStop(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        auto *up=button("seatUpButton");auto *device=QTest::createTouchDevice();
        const auto center=up->rect().center();
        QTest::touchEvent(up,device).press(0,center,up);QTRY_VERIFY(control->outputY()>0);
        QTest::touchEvent(up,device).release(0,center,up);QTRY_COMPARE(control->outputY(),0);
        QTest::mouseClick(button("seatNextButton"),Qt::LeftButton);QCOMPARE(control->inputX(),100);
        window->hide();QCOMPARE(control->inputX(),0);QCOMPARE(control->outputX(),0);
        QTest::qWait(200);QCOMPARE(control->outputX(),0);
    }
    void seatingScreenshot(){
        const auto folder=qEnvironmentVariable("ATTENDANT_SEATING_SCREENSHOTS");if(folder.isEmpty())return;
        QTranslator german;QVERIFY(german.load(WIDGET_TEST_TRANSLATIONS));qApp->installTranslator(&german);
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        for(int i=0;i<8;++i){
            if(i>0){QTest::mouseClick(button("seatNextButton"),Qt::LeftButton);QTRY_VERIFY(button("seatNextButton")->isEnabled());}
            QTest::qWait(30);
            QVERIFY(window->grab().save(folder+QString("/seating-%1-de.png").arg(i)));
        }
        qApp->removeTranslator(&german);
    }
    void seatingConflictingConfirmationStopsCachedPulse(){
        SeatPanel panel;panel.setAxisDisplays({{"32",4},{"33",1},{"34",7}});panel.show();panel.setSelection(SeatAxis::Lift,1);panel.setInputActive(true);
        auto *next=panel.findChild<QPushButton *>("seatNextButton");QSignalSpy input(&panel,&SeatPanel::inputRequested);
        QTest::mouseClick(next,Qt::LeftButton);QCOMPARE(input.last().at(0).toDouble(),100.0);
        panel.setSelection(SeatAxis::Backrest,2);panel.setSelection(SeatAxis::Tilt,3);
        QCOMPARE(input.last().at(0).toDouble(),0.0);QTest::qWait(250);
        QCOMPARE(input.last().at(0).toDouble(),0.0);QCOMPARE(input.last().at(1).toDouble(),0.0);
    }
    void confirmedSelectionClearsOldTimeoutCaptionWithoutAnotherPulse(){
        SeatPanel panel;panel.setAxisDisplays({{"32",36},{"33",1}});panel.show();panel.setSelection(SeatAxis::Lift,1);panel.setInputActive(true);
        auto *caption=panel.findChild<QLabel *>("seatNameLabel");auto *next=panel.findChild<QPushButton *>("seatNextButton");
        QSignalSpy input(&panel,&SeatPanel::inputRequested);QTest::mouseClick(next,Qt::LeftButton);
        QTRY_VERIFY_WITH_TIMEOUT(caption->text().contains("not confirmed"),1600);
        QCOMPARE(input.last().at(0).toDouble(),0.0);
        panel.setSelection(SeatAxis::Backrest,2,"Demo Backrest");
        QCOMPARE(caption->text(),QString("Demo Backrest"));QVERIFY(panel.findChild<QPushButton *>("seatUpButton")->isEnabled());
        QTest::qWait(300);QCOMPARE(input.last().at(0).toDouble(),0.0);QCOMPARE(input.last().at(1).toDouble(),0.0);
        QVERIFY(next->isEnabled());
    }
    void icsLiftBackrestAndTiltHaveDifferentCorrectHighlights(){
        QJsonObject labels{{"schema",2},{"modes",QJsonObject()},{"profiles",QJsonObject()},
            {"axes",QJsonObject{{"32","Lift"},{"33",QString::fromUtf8("Rückenlehne")},{"34","Kanteln"}}},
            {"axis_displays",QJsonObject{{"32",36},{"33",1},{"34",7}}},{"axis_enabled",QJsonObject{{"32",true},{"33",true},{"34",true}}}};
        QVERIFY(control->setConfiguredNames(labels));QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        const auto folder=qEnvironmentVariable("ATTENDANT_SEATING_SCREENSHOTS");
        auto *view=window->findChild<SeatView *>();
        for(int step=0;step<3;++step) {
            if(step){QTest::mouseClick(button("seatNextButton"),Qt::LeftButton);QTRY_VERIFY(button("seatNextButton")->isEnabled());}
            unsigned highlighted=0;
            for(auto *item:view->scene()->items())if(item->isVisible()&&item->data(1).toBool())highlighted|=item->data(0).toUInt();
            QCOMPARE(highlighted,unsigned(QList<int>{36,1,7}[step]));
            if(!folder.isEmpty())QVERIFY(window->grab().save(folder+QString("/ics-seat-%1.png").arg(step)));
        }
    }
    void receivedFootplateSidesMatchCaptionsAndGraphicsAcrossWrap(){
        SeatPanel panel;panel.setAvailableAxes({{"32",true},{"46",true},{"47",true}});
        panel.loadReferenceArtwork();
        panel.show();panel.setInputActive(true);QTest::qWait(20);
        auto *view=panel.findChild<SeatView *>();auto *caption=panel.findChild<QLabel *>("seatNameLabel");
        SeatingSelection selection;qint64 now=0;double leftCenter=0,rightCenter=0;
        for(unsigned code:{0x2e,0x2f,0x20,0x2f,0x2e}) {
            selection.receive(0x0c180400,QByteArray::fromHex("0202"),now);
            selection.receive(0x0c180401,QByteArray::fromHex(QByteArray::number(code,16)+"0101"),now+10);
            const auto draw=code==0x20?QByteArray("370101 380101"):
                code==0x2e?QByteArray("020101 3A0101 340101"):QByteArray("030101 3A0101 340101");
            for(const auto &token:draw.split(' '))selection.receive(0x0c180401,QByteArray::fromHex(token),now+20);
            selection.receive(0x0c180400,QByteArray::fromHex("0201"),now+30);
            panel.setSelection(selection.axis(),selection.revision(),{},int(selection.pictureMask()));
            unsigned highlighted=0;QRectF bounds;
            for(auto *item:view->scene()->items())if(item->isVisible()&&item->data(1).toBool()){highlighted|=item->data(0).toUInt();bounds|=item->sceneBoundingRect();}
            QCOMPARE(highlighted,code==0x20?36u:code==0x2e?16u:8u);
            QVERIFY(panel.findChild<QPushButton *>("seatUpButton")->isEnabled());
            QVERIFY(panel.findChild<QPushButton *>("seatDownButton")->isEnabled());
            if(code!=0x20) {
                QCOMPARE(caption->text(),code==0x2e?QString("Left footplate"):QString("Right footplate"));
                if(code==0x2e)leftCenter=bounds.center().x();else rightCenter=bounds.center().x();
                const auto folder=qEnvironmentVariable("ATTENDANT_FOOT_SCREENSHOTS");
                if(!folder.isEmpty())QVERIFY(panel.grab().save(folder+QString("/ics-foot-%1-en.png").arg(code,2,16)));
            }
            now+=100;
        }
        QVERIFY(rightCenter<leftCenter); // Perspective: sitter's right is the far, screen-left foot.
    }
    void actualConfigurationAndReceivedPictureControlAnArbitraryIcsAxis(){
        ConfiguredNames names;QVERIFY(names.load({{"schema",2},{"modes",QJsonObject()},{"profiles",QJsonObject()},{"axes",QJsonObject()},
            {"seating_family","ics"},{"axis_displays",QJsonObject()},{"ics_icon_order",QJsonObject{{"44",2},{"32",0}}}}));
        SeatPanel panel;panel.setAvailableAxes(names.availability());panel.setInputActive(true);panel.show();
        SeatingSelection selection;selection.receive(0x0c180400,QByteArray::fromHex("0202"),0);
        for(const auto token:{"2C0101","370101","380101"})selection.receive(0x0c180401,QByteArray::fromHex(token),20);
        selection.receive(0x0c180400,QByteArray::fromHex("0201"),50);
        panel.setSelection(selection.axis(),selection.revision(),"Configured axis",int(selection.pictureMask()));
        auto *up=panel.findChild<QPushButton *>("seatUpButton");QVERIFY(up->isEnabled());
        QSignalSpy input(&panel,&SeatPanel::inputRequested);QTest::mousePress(up,Qt::LeftButton);QCOMPARE(input.last().at(1).toDouble(),100.0);
        QTest::mouseRelease(up,Qt::LeftButton);QCOMPARE(input.last().at(1).toDouble(),0.0);
        panel.setSelection(selection.axis(),selection.revision()+1,"Configured axis",0);QVERIFY(!up->isEnabled());
        panel.setAvailableAxes({{"44",false}});QVERIFY(!panel.findChild<QPushButton *>("seatNextButton")->isEnabled());
    }
    void liftNextDoesNotSkipConfiguredBackrestWhenItsPictureArrivesLater(){
        SeatPanel panel;panel.setAvailableAxes({{"32",true},{"33",true},{"34",true}});panel.show();panel.setInputActive(true);
        panel.setSelection(SeatAxis::Lift,1,"Lift",36);
        auto *caption=panel.findChild<QLabel *>("seatNameLabel");auto *next=panel.findChild<QPushButton *>("seatNextButton");
        auto *up=panel.findChild<QPushButton *>("seatUpButton");QSignalSpy input(&panel,&SeatPanel::inputRequested);
        QTest::mouseClick(next,Qt::LeftButton);panel.setSelection(SeatAxis::Unknown,1,{},0);
        QCOMPARE(caption->text(),QString("Lift"));QVERIFY(!next->isEnabled());QVERIFY(!up->isEnabled());
        const auto screenshot=qEnvironmentVariable("ATTENDANT_PENDING_SCREENSHOT");
        if(!screenshot.isEmpty())QVERIFY(panel.grab().save(screenshot));
        panel.setSelection(SeatAxis::Backrest,2,QString::fromUtf8("Rücken"),0);
        QTRY_VERIFY(next->isEnabled());QCOMPARE(caption->text(),QString::fromUtf8("Rücken"));QVERIFY(!up->isEnabled());
        QCOMPARE(input.last().at(0).toDouble(),0.0);const auto complete=input.size();
        panel.setSelection(SeatAxis::Backrest,2,QString::fromUtf8("Rücken"),1);
        QVERIFY(up->isEnabled());QTest::qWait(350);
        for(int i=complete;i<input.size();++i){QCOMPARE(input[i][0].toDouble(),0.0);QCOMPARE(input[i][1].toDouble(),0.0);}
        QCOMPARE(caption->text(),QString::fromUtf8("Rücken"));
    }
    void drivingCursorStartsSlowlyRampsAndRestartsAfterRelease(){
        take();auto *target=button("profileButton");target->setFocus();
        const auto speed=control->inputLimit();
        QTest::keyPress(target,Qt::Key_Up);QCOMPARE(control->inputY(),10);QVERIFY(control->outputY()>0);
        QTest::qWait(350);QVERIFY(control->inputY()>10);QVERIFY(control->inputY()<25);
        const auto before=control->inputY();
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Up,Qt::NoModifier,{},true);QApplication::sendEvent(target,&repeat);
        QKeyEvent repeatRelease(QEvent::KeyRelease,Qt::Key_Up,Qt::NoModifier,{},true);QApplication::sendEvent(target,&repeatRelease);
        QCOMPARE(control->inputY(),before);
        QTRY_COMPARE_WITH_TIMEOUT(control->inputY(),100,5500);QCOMPARE(control->inputLimit(),speed);
        QTest::qWait(100);QCOMPARE(control->inputY(),100);
        QSignalSpy input(pad,&JoystickView::inputRequested);
        QTest::keyPress(target,Qt::Key_Right);QVERIFY(!input.isEmpty());
        const auto diagonal=input.last();QVERIFY(diagonal[0].toDouble()>0);QVERIFY(diagonal[1].toDouble()>0);
        QVERIFY(std::hypot(diagonal[0].toDouble(),diagonal[1].toDouble())<=100.000001);
        QTest::keyRelease(target,Qt::Key_Right);QCOMPARE(control->inputX(),0);QCOMPARE(control->inputY(),100);
        QTest::keyRelease(target,Qt::Key_Up);QCOMPARE(control->inputY(),0);QCOMPARE(control->outputY(),0);
        QTest::keyPress(target,Qt::Key_Down);QCOMPARE(control->inputY(),-10);
        QTest::keyRelease(target,Qt::Key_Down);QCOMPARE(control->outputY(),0);
        for(auto key:{Qt::Key_Left,Qt::Key_Right}) {
            QTest::keyPress(target,key);QCOMPARE(control->inputX(),key==Qt::Key_Left?-10:10);
            QTest::keyRelease(target,key);QCOMPARE(control->outputX(),0);
        }
    }
    void drivingCursorDiagonalsRampEachDirectionAndConflictsStop(){
        take();auto *target=button("profileButton");target->setFocus();
        QTest::keyPress(target,Qt::Key_Up);QTest::qWait(350);const auto forward=control->inputY();
        QTest::keyPress(target,Qt::Key_Right);QCOMPARE(control->inputX(),10);QVERIFY(control->inputY()>=forward);
        QTest::keyRelease(target,Qt::Key_Right);QCOMPARE(control->inputX(),0);QVERIFY(control->inputY()>=forward);
        QTest::keyPress(target,Qt::Key_Down);QCOMPARE(control->outputX(),0);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Down);QTest::qWait(100);QCOMPARE(control->outputY(),0);
        QTest::keyPress(target,Qt::Key_Right);QCOMPARE(control->outputX(),0);
        QTest::keyRelease(target,Qt::Key_Right);QTest::keyRelease(target,Qt::Key_Up);
        QTest::keyPress(target,Qt::Key_Up);QCOMPARE(control->inputY(),10);
        QTest::keyRelease(target,Qt::Key_Up);
    }
    void drivingCursorCancellationRequiresFreshPressAndLeavesEditorsAlone(){
        take();auto *target=button("profileButton");target->setFocus();
        QTest::keyPress(target,Qt::Key_Up);QVERIFY(control->outputY()>0);
        QWidget other;other.show();other.activateWindow();QVERIFY(QTest::qWaitForWindowActive(&other));QTRY_COMPARE(control->outputY(),0);
        window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Up,Qt::NoModifier,{},true);QApplication::sendEvent(target,&repeat);
        QCOMPARE(control->outputY(),0);QTest::keyRelease(target,Qt::Key_Up);
        QTest::keyPress(target,Qt::Key_Up);QCOMPARE(control->inputY(),10);
        QTest::keyClick(target,Qt::Key_Escape);QCOMPARE(control->outputY(),0);
        QApplication::sendEvent(target,&repeat);QTest::qWait(100);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Up);
        QTest::keyPress(target,Qt::Key_Up);QTest::keyClick(target,Qt::Key_M);QCOMPARE(control->modeNumber(),2);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Up);QTest::keyClick(target,Qt::Key_M);QCOMPARE(control->modeNumber(),1);
        QTest::keyPress(target,Qt::Key_Up,Qt::ControlModifier);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Up,Qt::ControlModifier);
        QTest::keyPress(target,Qt::Key_Up);window->hide();QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Up);window->show();window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));window->syncApplicationActive();
        QLineEdit edit(window.get());edit.show();edit.setFocus();edit.setText("abc");edit.setCursorPosition(2);
        QTest::keyClick(&edit,Qt::Key_Left);QCOMPARE(edit.cursorPosition(),1);QCOMPARE(control->outputX(),0);
        QTest::keyPress(&edit,Qt::Key_Up);QCOMPARE(control->outputY(),0);QTest::keyRelease(&edit,Qt::Key_Up);
    }
    void seatingCursorKeysHoldMoveAndSelectOncePerPress(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();auto *target=button("profileButton");target->setFocus();
        for(auto key:{Qt::Key_Up,Qt::Key_Down}) {
            QTest::keyPress(target,key);QCOMPARE(control->inputY(),key==Qt::Key_Up?100:-100);
            QTest::qWait(350);QVERIFY(control->outputY()!=0);QTest::keyRelease(target,key);QCOMPARE(control->outputY(),0);
        }
        QTest::keyPress(target,Qt::Key_Right);QCOMPARE(control->seatAxis(),SeatAxis::Backrest);
        QTRY_VERIFY(button("seatNextButton")->isEnabled());
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Right,Qt::NoModifier,{},true);QApplication::sendEvent(target,&repeat);
        QTest::qWait(300);QCOMPARE(control->seatAxis(),SeatAxis::Backrest);
        QTest::keyRelease(target,Qt::Key_Right);QTest::keyClick(target,Qt::Key_Left);QCOMPARE(control->seatAxis(),SeatAxis::Lift);
        QTRY_VERIFY(button("seatPreviousButton")->isEnabled());
        QTest::keyPress(target,Qt::Key_Up);QVERIFY(control->outputY()>0);
        QTest::keyPress(target,Qt::Key_Down);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Up);QTest::qWait(100);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Down);QTest::keyClick(target,Qt::Key_Up);QCOMPARE(control->outputY(),0);
        QTest::keyPress(target,Qt::Key_Up,Qt::ControlModifier);QCOMPARE(control->outputY(),0);
        QTest::keyRelease(target,Qt::Key_Up,Qt::ControlModifier);
    }
    void seatingCursorFocusLossNeedsFreshKeyPress(){
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();auto *target=button("profileButton");target->setFocus();
        QTest::keyPress(target,Qt::Key_Up);QVERIFY(control->outputY()>0);
        QWidget other;other.show();other.activateWindow();QVERIFY(QTest::qWaitForWindowActive(&other));QTRY_COMPARE(control->outputY(),0);
        window->activateWindow();QVERIFY(QTest::qWaitForWindowActive(window.get()));
        QKeyEvent repeat(QEvent::KeyPress,Qt::Key_Up,Qt::NoModifier,{},true);QApplication::sendEvent(target,&repeat);
        QCOMPARE(control->outputY(),0);QTest::keyRelease(target,Qt::Key_Up);
        QTest::keyPress(target,Qt::Key_Up);QVERIFY(control->outputY()>0);QTest::keyRelease(target,Qt::Key_Up);QCOMPARE(control->outputY(),0);
    }
    void seatGraphicsFollowMasksAndUnassignedAxesCannotMove(){
        SeatPanel panel;panel.setAxisDisplays({{"32",1},{"33",31},{"34",61},{"35",16},{"36",8},{"37",0}});
        auto *view=panel.findChild<SeatView *>();auto *up=panel.findChild<QPushButton *>("seatUpButton");
        for(const auto mask:{1,31,61,16,8,0}) {
            panel.setSelection(seatAxisFromCode(32+QList<int>{1,31,61,16,8,0}.indexOf(mask)));
            unsigned highlighted=0;
            for(auto *item:view->scene()->items()) {
                if(item->isVisible()&&item->data(1).toBool())highlighted|=item->data(0).toUInt();
            }
            QCOMPARE(highlighted,unsigned(mask));QCOMPARE(up->isEnabled(),mask!=0);
        }
        panel.setAxisDisplays({});QVERIFY(!up->isEnabled());
        QVERIFY(!panel.findChild<QPushButton *>("seatNextButton")->isEnabled());
        take();QTest::mouseClick(button("profileButton"),Qt::LeftButton);
        QJsonObject labels{{"schema",2},{"modes",QJsonObject()},{"profiles",QJsonObject()},{"axes",QJsonObject()},
                           {"axis_displays",QJsonObject{{"32",31},{"33",61},{"36",31}}},
                           {"axis_enabled",QJsonObject{{"32",false},{"33",false},{"36",true}}}};
        QVERIFY(control->setConfiguredNames(labels));control->setAxes(0,100);QCOMPARE(control->inputY(),0);
        control->setAxes(100,100);QCOMPARE(control->seatAxis(),SeatAxis::Function5);QCOMPARE(control->inputY(),0);
        control->setAxes(0,100);QCOMPARE(control->inputY(),100);
        labels["axis_displays"]=QJsonObject();QVERIFY(control->setConfiguredNames(labels));QCOMPARE(control->inputY(),0);
        control->setAxes(0,100);QCOMPARE(control->inputY(),0);
        // Legacy name-only caches cannot authorize a seat function.
        labels["schema"]=1;labels.remove("axis_displays");QVERIFY(control->setConfiguredNames(labels));
        control->setAxes(0,100);QCOMPARE(control->inputY(),0);
    }
    void playbackNavigationAndSeek(){
        PlaybackWindow playback(capture());playback.show();
        auto next=playback.findChild<QPushButton *>("nextEvent");auto previous=playback.findChild<QPushButton *>("previousEvent");
        QCOMPARE(playback.position(),0);QTest::mouseClick(next,Qt::LeftButton);QCOMPARE(playback.position(),5);
        QCOMPARE(playback.current().value("owner").toInt(),0);
        QTest::mouseClick(next,Qt::LeftButton);QCOMPARE(playback.position(),20);QCOMPARE(playback.current().value("phase").toString(),QString("Off"));
        QTest::mouseClick(previous,Qt::LeftButton);QCOMPARE(playback.position(),5);
        playback.seek(12);QCOMPARE(playback.current().value("x").toInt(),50);QCOMPARE(playback.current().value("y").toInt(),-20);
        playback.seek(-10);QCOMPARE(playback.position(),0);
        playback.findChild<QSlider *>("playbackTimeline")->setValue(60000);QCOMPARE(playback.position(),12);
    }
    void playbackPauseAndRestart(){
        PlaybackWindow playback(capture());playback.show();auto *play=playback.findChild<QPushButton *>("playPause");
        playback.seek(20);QTest::mouseClick(play,Qt::LeftButton);QTRY_VERIFY(playback.position()>0&&playback.position()<5);
        QTest::mouseClick(play,Qt::LeftButton);const auto paused=playback.position();QTest::qWait(100);QCOMPARE(playback.position(),paused);
    }
    void languageChangesRetranslateWidget(){
        QTranslator german;QVERIFY(german.load(WIDGET_TEST_TRANSLATIONS));qApp->installTranslator(&german);
        QTRY_COMPARE(window->windowTitle(),QString::fromUtf8("R-Net Steuerung"));
        QCOMPARE(button("takeControlButton")->text(),QString::fromUtf8("Übernehmen"));
        take();QCOMPARE(button("takeControlButton")->text(),QString::fromUtf8("Zurückgeben"));
        QVERIFY(button("takeControlButton")->fontMetrics().horizontalAdvance(button("takeControlButton")->text())<button("takeControlButton")->width()-12);
        qApp->removeTranslator(&german);QTRY_COMPARE(window->windowTitle(),QString("R-Net Control"));
    }
    void configuredModeProfileAndAxisNamesReplaceFallbacks(){
        const QJsonObject labels{{"schema",2},{"axis_displays",QJsonObject{{"32",36},{"36",31}}},{"modes",QJsonObject{{"0","Demo Drive"},{"1","Demo Seats"}}},
                                {"profiles",QJsonObject{{"7","Demo & Escort"}}},{"axes",QJsonObject{{"32","Demo Lift"},{"36","Demo Memory"}}}};
        QVERIFY(control->setConfiguredNames(labels));
        QCOMPARE(window->findChild<QLabel *>("profileDisplayLabel")->text(),QString("Demo & Escort"));
        QCOMPARE(window->findChild<QLabel *>("modeDisplayLabel")->text(),QString("Demo Drive"));
        QTest::mouseClick(button("profileButton"),Qt::LeftButton);take();
        auto *caption=window->findChild<QLabel *>("seatNameLabel");QCOMPARE(caption->text(),QString("Demo Lift"));
        QCOMPARE(window->findChild<QLabel *>("modeDisplayLabel")->text(),QString("Demo Seats"));
        QTest::mouseClick(button("seatNextButton"),Qt::LeftButton);QTRY_VERIFY(button("seatNextButton")->isEnabled());
        QCOMPARE(control->seatAxis(),SeatAxis::Function5);QCOMPARE(caption->text(),QString("Demo Memory"));
        QTest::mouseClick(button("seatPreviousButton"),Qt::LeftButton);QTRY_VERIFY(button("seatPreviousButton")->isEnabled());
        QCOMPARE(control->seatAxis(),SeatAxis::Lift);QCOMPARE(caption->text(),QString("Demo Lift"));
        QTest::mouseClick(button("seatPreviousButton"),Qt::LeftButton);QTRY_VERIFY(button("seatPreviousButton")->isEnabled());
        QCOMPARE(control->seatAxis(),SeatAxis::Function5);QCOMPARE(caption->text(),QString("Demo Memory"));
        const auto folder=qEnvironmentVariable("ATTENDANT_SEATING_SCREENSHOTS");
        if(!folder.isEmpty())QVERIFY(window->grab().save(folder+"/configured-names-demo.png"));
        auto longNames=labels;longNames["profiles"]=QJsonObject{{"7",QString(96,'W')}};
        longNames["modes"]=QJsonObject{{"1",QString(96,'M')}};QVERIFY(control->setConfiguredNames(longNames));
        QVERIFY(window->minimumWidth()<=650);
        QVERIFY(window->findChild<QLabel *>("profileDisplayLabel")->text().size()<96);
        QVERIFY(window->findChild<QLabel *>("modeDisplayLabel")->toolTip().contains(QString(96,'M')));
    }
};
QTEST_MAIN(WidgetsTest)
#include "attendant_widgets_test.moc"
