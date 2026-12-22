/**
 * @file PreferencesTest.h
 * @brief Preferences test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for preferences.
 */
class PreferencesTest final : public QObject {
    Q_OBJECT
    /**
     * @brief Temp retained by this instance.
     */
    QTemporaryDir temp_;
    /**
     * @brief Verifies original using the test fixture.
     * @return The original result.
     */
    AppSettings original();
  private slots:
    /**
     * @brief Verifies rnet clock frame using the test fixture.
     */
    void rnetClockFrame();
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies init using the test fixture.
     */
    void init();
    /**
     * @brief Verifies new defaults and live settings using the test fixture.
     */
    void newDefaultsAndLiveSettings();
    /**
     * @brief Verifies roundtrip validation and unique backups using the test fixture.
     */
    void roundtripValidationAndUniqueBackups();
    /**
     * @brief Verifies vertical tabs cancel apply and live translation using the test fixture.
     */
    void verticalTabsCancelApplyAndLiveTranslation();
    /**
     * @brief Verifies heartbeat consumes shared frames using the test fixture.
     */
    void heartbeatConsumesSharedFrames();
};
