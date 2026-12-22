/**
 * @file RemoteUiTest.cpp
 * @brief Remote ui test.
 */
#include "RemoteUiTest.h"
#include "functions.h"

void RemoteUiTest::joystickOutsidePressCannotDriveInTheOfflineRemote() {
    RemoteClient client;
    RemoteWindow window(&client);
    client.demonstrate();
    window.show();
    window.activateWindow();
    QTest::qWait(80);
    auto *pad = window.findChild<JoystickView *>();
    QVERIFY(pad);
    QVERIFY(pad->isEnabled());
    const auto point = [&](int x, int y) { return pad->mapFromScene(QPointF(x, -y)); };
    QTest::mousePress(pad->viewport(), Qt::LeftButton, Qt::NoModifier, point(110, 110));
    QCOMPARE(client.state().x, 0);
    QCOMPARE(client.state().y, 0);
    QTest::mouseMove(pad->viewport(), point(0, 70));
    QTest::qWait(60);
    QCOMPARE(client.state().x, 0);
    QCOMPARE(client.state().y, 0);
    QTest::mouseRelease(pad->viewport(), Qt::LeftButton, Qt::NoModifier, point(0, 70));
    QTest::mousePress(pad->viewport(), Qt::LeftButton, Qt::NoModifier, point(0, 70));
    QTRY_VERIFY(client.state().y > 0);
    QTest::mouseRelease(pad->viewport(), Qt::LeftButton, Qt::NoModifier, point(0, 70));
    QTRY_COMPARE(client.state().y, 0);
}

void RemoteUiTest::disconnectedDoesNotEnableControl() {
    RemoteClient client;
    RemoteWindow window(&client);
    window.show();
    QVERIFY(!window.findChild<QPushButton *>("takeButton")->isEnabled());
    QVERIFY(!window.findChild<QPushButton *>("modeButton")->isEnabled());
    QVERIFY(!window.findChild<JoystickView *>()->isEnabled());
    QVERIFY(window.findChild<QLineEdit *>("keyEdit")->echoMode() == QLineEdit::Password);
}

void RemoteUiTest::completeOfflineUiWithExplicitTakeReturnPauseAndSeatSelection() {
    RemoteClient client;
    RemoteWindow window(&client);
    client.demonstrate();
    window.show();
    window.activateWindow();
    QTest::qWait(80);
    auto button = [&](const char *name) { return window.findChild<QPushButton *>(name); };
    QVERIFY(client.ready());
    QVERIFY(button("modeButton")->isEnabled());
    QTest::mouseClick(button("speedButton"), Qt::LeftButton);
    QCOMPARE(client.state().speed, quint8(40));
    QTest::mouseClick(button("modeButton"), Qt::LeftButton);
    QCOMPARE(client.state().mode, quint8(2));
    auto *seat = window.findChild<SeatPanel *>();
    QVERIFY(seat->isVisible());
    QTest::mouseClick(seat->findChild<QPushButton *>("seatNextButton"), Qt::LeftButton);
    QTRY_VERIFY_WITH_TIMEOUT(seat->findChild<QPushButton *>("seatNextButton")->isEnabled(), 1500);
    QVERIFY(client.state().axis != 0x20);
    QTest::mousePress(seat->findChild<QPushButton *>("seatUpButton"), Qt::LeftButton);
    QTRY_COMPARE(client.state().y, 100);
    QTest::mouseRelease(seat->findChild<QPushButton *>("seatUpButton"), Qt::LeftButton);
    QTRY_COMPARE(client.state().y, 0);
    QTest::mouseClick(button("takeButton"), Qt::LeftButton);
    QVERIFY(!(client.state().flags & ble::Owned));
    QVERIFY(button("takeButton")->isEnabled());
    QTest::mouseClick(button("takeButton"), Qt::LeftButton);
    QVERIFY(client.state().flags & ble::Owned);
    QTest::mouseClick(button("pauseButton"), Qt::LeftButton);
    QVERIFY(client.state().flags & ble::Suspended);
    QVERIFY(!button("takeButton")->isEnabled());
    QTest::mouseClick(button("pauseButton"), Qt::LeftButton);
    QVERIFY(!(client.state().flags & ble::Suspended));
    QVERIFY(!(client.state().flags & ble::Owned));
    QTest::mouseClick(button("takeButton"), Qt::LeftButton);
    QVERIFY(client.state().flags & ble::Owned);
}
