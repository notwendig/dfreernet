/**
 * @file WidgetsTest.h
 * @brief Widgets test.
 */
#pragma once
#include "types.h"
#include <memory>

/**
 * @brief Regression fixture for widgets.
 */
class WidgetsTest : public QObject {
    Q_OBJECT
    /**
     * @brief Preferences dir retained by this instance.
     */
    QTemporaryDir preferencesDir;
    /**
     * @brief Control retained by this instance.
     */
    std::unique_ptr<AttendantController> control;
    /**
     * @brief Window retained by this instance.
     */
    std::unique_ptr<AttendantWindow> window;
    /**
     * @brief Pad retained by this instance.
     */
    JoystickView *pad = nullptr;
    /**
     * @brief Verifies button using the test fixture.
     * @param name Display, object or resource name.
     * @return The button result.
     */
    QPushButton *button(const char *name);
    /**
     * @brief Verifies point using the test fixture.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     * @return The point result.
     */
    QPoint point(double x, double y);
    /**
     * @brief Verifies take using the test fixture.
     */
    void take();
    /**
     * @brief Verifies press using the test fixture.
     */
    void press();
    /**
     * @brief Verifies move using the test fixture.
     * @param x Horizontal component or coordinate.
     * @param y Vertical component or coordinate.
     */
    void move(double x, double y);
    /**
     * @brief Verifies release using the test fixture.
     */
    void release();
    /**
     * @brief Verifies capture using the test fixture.
     * @return The capture result.
     */
    CapturePlayback capture();
  private slots:
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies init using the test fixture.
     */
    void init();
    /**
     * @brief Verifies cleanup using the test fixture.
     */
    void cleanup();
    /**
     * @brief Verifies battery gauge shows received percentage in both modes using the test fixture.
     */
    void batteryGaugeShowsReceivedPercentageInBothModes();
    /**
     * @brief Verifies seating cursor selection survives disabling the focused button using the test
     * fixture.
     */
    void seatingCursorSelectionSurvivesDisablingTheFocusedButton();
    /**
     * @brief Verifies complete gui scene renders and retains controls using the test fixture.
     */
    void completeGuiSceneRendersAndRetainsControls();
    /**
     * @brief Verifies cjsm softkeys and designer layout using the test fixture.
     */
    void cjsmSoftkeysAndDesignerLayout();
    /**
     * @brief Verifies driving and seating keep the same window and panel geometry using the test
     * fixture.
     */
    void drivingAndSeatingKeepTheSameWindowAndPanelGeometry();
    /**
     * @brief Verifies softkey short hold and cancellation are exclusive using the test fixture.
     */
    void softkeyShortHoldAndCancellationAreExclusive();
    /**
     * @brief Verifies cjsm softkeys use read configuration and explicit speed directions using the
     * test fixture.
     */
    void cjsmSoftkeysUseReadConfigurationAndExplicitSpeedDirections();
    /**
     * @brief Verifies cjsm screenshots using the test fixture.
     */
    void cjsmScreenshots();
    /**
     * @brief Verifies preferences persist geometry hotkeys and layout using the test fixture.
     */
    void preferencesPersistGeometryHotkeysAndLayout();
    /**
     * @brief Verifies matching hotkeys underline existing text instead of appending using the test
     * fixture.
     */
    void matchingHotkeysUnderlineExistingTextInsteadOfAppending();
    /**
     * @brief Verifies all action hotkeys have hints and seat bindings are configurable using the
     * test fixture.
     */
    void allActionHotkeysHaveHintsAndSeatBindingsAreConfigurable();
    /**
     * @brief Verifies legacy hotkeys migrate without losing custom bindings using the test fixture.
     */
    void legacyHotkeysMigrateWithoutLosingCustomBindings();
    /**
     * @brief Verifies hotkeys respect hold focus and dialog editing using the test fixture.
     */
    void hotkeysRespectHoldFocusAndDialogEditing();
    /**
     * @brief Verifies optional pdf chair keeps foot sides and omits printed telemetry using the
     * test fixture.
     */
    void optionalPdfChairKeepsFootSidesAndOmitsPrintedTelemetry();
    /**
     * @brief Verifies malformed reference vectors keep the fallback drawing using the test fixture.
     */
    void malformedReferenceVectorsKeepTheFallbackDrawing();
    /**
     * @brief Verifies reference footrests stay parallel and show up down arrows using the test
     * fixture.
     */
    void referenceFootrestsStayParallelAndShowUpDownArrows();
    /**
     * @brief Verifies reference legrest and length use different movement symbols using the test
     * fixture.
     */
    void referenceLegrestAndLengthUseDifferentMovementSymbols();
    /**
     * @brief Verifies ics caption uses configured text and neutral option fallback using the test
     * fixture.
     */
    void icsCaptionUsesConfiguredTextAndNeutralOptionFallback();
    /**
     * @brief Verifies ble failure is visible without replacing can state using the test fixture.
     */
    void bleFailureIsVisibleWithoutReplacingCanState();
    /**
     * @brief Verifies takeover and return using the test fixture.
     */
    void takeoverAndReturn();
    /**
     * @brief Verifies mouse release and speed rearm using the test fixture.
     */
    void mouseReleaseAndSpeedRearm();
    /**
     * @brief Verifies mouse must start inside the visible joystick circle using the test fixture.
     */
    void mouseMustStartInsideTheVisibleJoystickCircle();
    /**
     * @brief Verifies touch must start inside the visible joystick circle using the test fixture.
     */
    void touchMustStartInsideTheVisibleJoystickCircle();
    /**
     * @brief Verifies rejected mouse cannot borrow active touch using the test fixture.
     */
    void rejectedMouseCannotBorrowActiveTouch();
    /**
     * @brief Verifies held pointer and neutral stay fresh using the test fixture.
     */
    void heldPointerAndNeutralStayFresh();
    /**
     * @brief Verifies keyboard and profile speed cycles using the test fixture.
     */
    void keyboardAndProfileSpeedCycles();
    /**
     * @brief Verifies axes reach full range and are radially clamped using the test fixture.
     */
    void axesReachFullRangeAndAreRadiallyClamped();
    /**
     * @brief Verifies hidden window keeps neutral ownership using the test fixture.
     */
    void hiddenWindowKeepsNeutralOwnership();
    /**
     * @brief Verifies focus change requires fresh gesture using the test fixture.
     */
    void focusChangeRequiresFreshGesture();
    /**
     * @brief Verifies suspension discards held pointer using the test fixture.
     */
    void suspensionDiscardsHeldPointer();
    /**
     * @brief Verifies touch release and cancel neutralize using the test fixture.
     */
    void touchReleaseAndCancelNeutralize();
    /**
     * @brief Verifies second touch cancels gesture using the test fixture.
     */
    void secondTouchCancelsGesture();
    /**
     * @brief Verifies seating replaces joystick and cycles mapped functions with wrap using the
     * test fixture.
     */
    void seatingReplacesJoystickAndCyclesMappedFunctionsWithWrap();
    /**
     * @brief Verifies seating movement hold release and focus using the test fixture.
     */
    void seatingMovementHoldReleaseAndFocus();
    /**
     * @brief Verifies seating suspend return and mode change cancel held movement using the test
     * fixture.
     */
    void seatingSuspendReturnAndModeChangeCancelHeldMovement();
    /**
     * @brief Verifies unknown seating selection disables movement and keyboard release stops using
     * the test fixture.
     */
    void unknownSeatingSelectionDisablesMovementAndKeyboardReleaseStops();
    /**
     * @brief Verifies seating touch release and selection pulse hide stop using the test fixture.
     */
    void seatingTouchReleaseAndSelectionPulseHideStop();
    /**
     * @brief Verifies seating screenshot using the test fixture.
     */
    void seatingScreenshot();
    /**
     * @brief Verifies seating conflicting confirmation stops cached pulse using the test fixture.
     */
    void seatingConflictingConfirmationStopsCachedPulse();
    /**
     * @brief Verifies confirmed selection clears old timeout caption without another pulse using
     * the test fixture.
     */
    void confirmedSelectionClearsOldTimeoutCaptionWithoutAnotherPulse();
    /**
     * @brief Verifies ics lift backrest and tilt have different correct highlights using the test
     * fixture.
     */
    void icsLiftBackrestAndTiltHaveDifferentCorrectHighlights();
    /**
     * @brief Verifies received footplate sides match captions and graphics across wrap using the
     * test fixture.
     */
    void receivedFootplateSidesMatchCaptionsAndGraphicsAcrossWrap();
    /**
     * @brief Verifies actual configuration and received picture control an arbitrary ics axis using
     * the test fixture.
     */
    void actualConfigurationAndReceivedPictureControlAnArbitraryIcsAxis();
    /**
     * @brief Verifies lift next does not skip configured backrest when its picture arrives later
     * using the test fixture.
     */
    void liftNextDoesNotSkipConfiguredBackrestWhenItsPictureArrivesLater();
    /**
     * @brief Verifies driving cursor starts slowly ramps and restarts after release using the test
     * fixture.
     */
    void drivingCursorStartsSlowlyRampsAndRestartsAfterRelease();
    /**
     * @brief Verifies driving cursor diagonals ramp each direction and conflicts stop using the
     * test fixture.
     */
    void drivingCursorDiagonalsRampEachDirectionAndConflictsStop();
    /**
     * @brief Verifies driving cursor cancellation requires fresh press and leaves editors alone
     * using the test fixture.
     */
    void drivingCursorCancellationRequiresFreshPressAndLeavesEditorsAlone();
    /**
     * @brief Verifies seating cursor keys hold move and select once per press using the test
     * fixture.
     */
    void seatingCursorKeysHoldMoveAndSelectOncePerPress();
    /**
     * @brief Verifies seating cursor focus loss needs fresh key press using the test fixture.
     */
    void seatingCursorFocusLossNeedsFreshKeyPress();
    /**
     * @brief Verifies seat graphics follow masks and unassigned axes cannot move using the test
     * fixture.
     */
    void seatGraphicsFollowMasksAndUnassignedAxesCannotMove();
    /**
     * @brief Verifies playback navigation and seek using the test fixture.
     */
    void playbackNavigationAndSeek();
    /**
     * @brief Verifies playback pause and restart using the test fixture.
     */
    void playbackPauseAndRestart();
    /**
     * @brief Verifies language changes retranslate widget using the test fixture.
     */
    void languageChangesRetranslateWidget();
    /**
     * @brief Verifies configured mode profile and axis names replace fallbacks using the test
     * fixture.
     */
    void configuredModeProfileAndAxisNamesReplaceFallbacks();
};
