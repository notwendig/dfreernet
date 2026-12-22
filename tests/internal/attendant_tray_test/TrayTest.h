/**
 * @file TrayTest.h
 * @brief Tray test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for tray.
 */
class TrayTest : public QObject {
    Q_OBJECT
    /**
     * @brief Preferences dir retained by this instance.
     */
    QTemporaryDir preferencesDir;
    /**
     * @brief Verifies action using the test fixture.
     * @param tray Tray supplied by the caller.
     * @param name Display, object or resource name.
     * @return The action result.
     */
    QAction *action(TrayController &tray, const char *name);
  private slots:
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies unavailable tray does not hide window using the test fixture.
     */
    void unavailableTrayDoesNotHideWindow();
    /**
     * @brief Verifies hide restore minimize and host loss using the test fixture.
     */
    void hideRestoreMinimizeAndHostLoss();
    /**
     * @brief Verifies suspend action returns control and resume does not take over using the test
     * fixture.
     */
    void suspendActionReturnsControlAndResumeDoesNotTakeOver();
    /**
     * @brief Verifies close main window only hides and menu quit actually closes using the test
     * fixture.
     */
    void closeMainWindowOnlyHidesAndMenuQuitActuallyCloses();
    /**
     * @brief Verifies start hidden waits for late desktop tray using the test fixture.
     */
    void startHiddenWaitsForLateDesktopTray();
    /**
     * @brief Verifies explicitly showing window cancels deferred suspend hide using the test
     * fixture.
     */
    void explicitlyShowingWindowCancelsDeferredSuspendHide();
    /**
     * @brief Verifies saved preferences and visible recovery override using the test fixture.
     */
    void savedPreferencesAndVisibleRecoveryOverride();
    /**
     * @brief Verifies german menu screenshot using the test fixture.
     */
    void germanMenuScreenshot();
    /**
     * @brief Verifies quit waits for accepted close using the test fixture.
     */
    void quitWaitsForAcceptedClose();
};
