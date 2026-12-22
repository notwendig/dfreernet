/**
 * @file SleepTest.h
 * @brief Sleep test.
 */
#pragma once
#include "FakeLogind.h"
#include "FakeIdle.h"
#include "types.h"

/**
 * @brief Regression fixture for sleep.
 */
class SleepTest final : public QObject {
    Q_OBJECT
    /**
     * @brief Bus retained by this instance.
     */
    QDBusConnection bus = QDBusConnection::sessionBus(); /**
                                                          * @brief Client retained by this instance.
                                                          */
    QDBusConnection client = QDBusConnection::connectToBus(
        QDBusConnection::SessionBus,
        "dfreernet-sleep-test-client"); /**
                                         * @brief Logind retained by this instance.
                                         */
    FakeLogind logind;                  /**
                                         * @brief Idle retained by this instance.
                                         */
    FakeIdle idle;
  private slots:
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies holds and releases locks using the test fixture.
     */
    void holdsAndReleasesLocks();
    /**
     * @brief Verifies late replies are released using the test fixture.
     */
    void lateRepliesAreReleased();
    /**
     * @brief Verifies destroyed owner does not leak cookie using the test fixture.
     */
    void destroyedOwnerDoesNotLeakCookie();
};
