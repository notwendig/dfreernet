/**
 * @file StartupDialogTest.h
 * @brief Startup dialog test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for startup dialog.
 */
class StartupDialogTest final : public QObject {
    Q_OBJECT
    /**
     * @brief Settings retained by this instance.
     */
    QTemporaryDir settings_;
  private slots:
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies exit rejects actual modal using the test fixture.
     */
    void exitRejectsActualModal();
    /**
     * @brief Verifies continue requires explicit choice every time using the test fixture.
     */
    void continueRequiresExplicitChoiceEveryTime();
    /**
     * @brief Verifies default enter exits using the test fixture.
     */
    void defaultEnterExits();
    /**
     * @brief Verifies real entry point rejects before opening configuration or can using the test
     * fixture.
     */
    void realEntryPointRejectsBeforeOpeningConfigurationOrCAN();
    /**
     * @brief Verifies english and german layout using the test fixture.
     */
    void englishAndGermanLayout();
};
