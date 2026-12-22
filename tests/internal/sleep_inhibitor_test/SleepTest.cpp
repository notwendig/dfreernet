/**
 * @file SleepTest.cpp
 * @brief Sleep test.
 */
#include "SleepTest.h"
#include "functions.h"

void SleepTest::initTestCase() {
    QVERIFY(bus.isConnected());
    QVERIFY(client.isConnected());
    QVERIFY(bus.registerService("org.freedesktop.login1"));
    QVERIFY(bus.registerService("org.freedesktop.ScreenSaver"));
    QVERIFY(
        bus.registerObject("/org/freedesktop/login1", &logind, QDBusConnection::ExportAllSlots));
    QVERIFY(
        bus.registerObject("/org/freedesktop/ScreenSaver", &idle, QDBusConnection::ExportAllSlots));
}

void SleepTest::holdsAndReleasesLocks() {
    SleepInhibitor lock(nullptr, client, client);
    lock.configure(true);
    QTRY_VERIFY(lock.sleepBlocked());
    QTRY_VERIFY(lock.idleBlocked());
    QCOMPARE(logind.lastWhat, QString("sleep:idle"));
    QCOMPARE(logind.calls, 1);
    QCOMPARE(idle.calls, 1);
    lock.configure(true);
    QTest::qWait(30);
    QCOMPARE(logind.calls, 1);
    QCOMPARE(idle.calls, 1);
    QVERIFY(!logind.released());
    lock.configure(false);
    QVERIFY(!lock.sleepBlocked());
    QVERIFY(!lock.idleBlocked());
    QTRY_COMPARE(idle.releases, 1);
    QTRY_VERIFY(logind.released());
}

void SleepTest::lateRepliesAreReleased() {
    idle.delayed = true;
    SleepInhibitor lock(nullptr, client, client);
    lock.configure(true);
    QTRY_COMPARE(idle.calls, 2);
    lock.configure(false);
    idle.answer();
    QTRY_COMPARE(idle.releases, 2);
    QTRY_VERIFY(logind.released());
    QVERIFY(!lock.idleBlocked());
    idle.delayed = false;
}

void SleepTest::destroyedOwnerDoesNotLeakCookie() {
    idle.delayed = true;
    auto *lock = new SleepInhibitor(nullptr, client, client);
    lock->configure(true);
    QTRY_COMPARE(idle.calls, 3);
    delete lock;
    idle.answer();
    QTRY_COMPARE(idle.releases, 3);
    QTRY_VERIFY(logind.released());
    idle.delayed = false;
}
