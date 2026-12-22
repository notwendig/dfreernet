/**
 * @file AttendantTest.h
 * @brief Attendant test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for attendant.
 */
class AttendantTest : public QObject {
    Q_OBJECT
    /**
     * @brief Verifies confirm profile using the test fixture.
     * @param control Control supplied by the caller.
     * @param attendant Attendant supplied by the caller.
     * @param time Monotonic current time in milliseconds.
     */
    static void confirmProfile(CanControl &control, bool attendant, qint64 time);
  private slots:
    /**
     * @brief Verifies battery telemetry validates frames and expires without refreshing bad data
     * using the test fixture.
     */
    void batteryTelemetryValidatesFramesAndExpiresWithoutRefreshingBadData();
    /**
     * @brief Verifies battery reception works without transmission and clears on power or link loss
     * using the test fixture.
     */
    void batteryReceptionWorksWithoutTransmissionAndClearsOnPowerOrLinkLoss();
    /**
     * @brief Verifies startup takeover selects saved mode only after confirmed profile using the
     * test fixture.
     */
    void startupTakeoverSelectsSavedModeOnlyAfterConfirmedProfile();
    /**
     * @brief Verifies automatic startup cannot bypass registration or configuration using the test
     * fixture.
     */
    void automaticStartupCannotBypassRegistrationOrConfiguration();
    /**
     * @brief Verifies accessory requests need confirmed ownership and never release it using the
     * test fixture.
     */
    void accessoryRequestsNeedConfirmedOwnershipAndNeverReleaseIt();
    /**
     * @brief Verifies seating feedback is read only and resets on power down using the test
     * fixture.
     */
    void seatingFeedbackIsReadOnlyAndResetsOnPowerDown();
    /**
     * @brief Verifies initial observer open does not latch power down using the test fixture.
     */
    void initialObserverOpenDoesNotLatchPowerDown();
    /**
     * @brief Verifies existing traffic waits for common power on using the test fixture.
     */
    void existingTrafficWaitsForCommonPowerOn();
    /**
     * @brief Verifies registered resume never enables control on failed transport using the test
     * fixture.
     */
    void registeredResumeNeverEnablesControlOnFailedTransport();
    /**
     * @brief Verifies registration only disables driving using the test fixture.
     */
    void registrationOnlyDisablesDriving();
    /**
     * @brief Verifies profile acknowledgement precedes mode and joystick using the test fixture.
     */
    void profileAcknowledgementPrecedesModeAndJoystick();
    /**
     * @brief Verifies attendant output remains in profile eight using the test fixture.
     */
    void attendantOutputRemainsInProfileEight();
    /**
     * @brief Verifies live enrollment blocked after fault using the test fixture.
     */
    void liveEnrollmentBlockedAfterFault();
    /**
     * @brief Verifies enrollment responds and times out using the test fixture.
     */
    void enrollmentRespondsAndTimesOut();
    /**
     * @brief Verifies enrollment matches private startup trace using the test fixture.
     */
    void enrollmentMatchesPrivateStartupTrace();
    /**
     * @brief Verifies registered boot does not restart enrollment using the test fixture.
     */
    void registeredBootDoesNotRestartEnrollment();
    /**
     * @brief Verifies automatic startup requires explicit enumeration and matching peers using the
     * test fixture.
     */
    void automaticStartupRequiresExplicitEnumerationAndMatchingPeers();
    /**
     * @brief Verifies controller needs fresh input updates using the test fixture.
     */
    void controllerNeedsFreshInputUpdates();
    /**
     * @brief Verifies power down stays latched until new power on using the test fixture.
     */
    void powerDownStaysLatchedUntilNewPowerOn();
    /**
     * @brief Verifies registered boot matches private original trace using the test fixture.
     */
    void registeredBootMatchesPrivateOriginalTrace();
    /**
     * @brief Verifies startup tables require peer progress using the test fixture.
     */
    void startupTablesRequirePeerProgress();
    /**
     * @brief Verifies startup tables have an overall deadline using the test fixture.
     */
    void startupTablesHaveAnOverallDeadline();
    /**
     * @brief Verifies profile table reply waits for matching pm record using the test fixture.
     */
    void profileTableReplyWaitsForMatchingPmRecord();
    /**
     * @brief Verifies enrollment starts tables after full roster using the test fixture.
     */
    void enrollmentStartsTablesAfterFullRoster();
    /**
     * @brief Verifies startup tables match private trace using the test fixture.
     */
    void startupTablesMatchPrivateTrace();
    /**
     * @brief Verifies readiness needs both reads and all peers using the test fixture.
     */
    void readinessNeedsBothReadsAndAllPeers();
    /**
     * @brief Verifies readiness matches original restart using the test fixture.
     */
    void readinessMatchesOriginalRestart();
    /**
     * @brief Verifies startup configuration exchange using the test fixture.
     */
    void startupConfigurationExchange();
    /**
     * @brief Verifies startup configuration matches private trace using the test fixture.
     */
    void startupConfigurationMatchesPrivateTrace();
    /**
     * @brief Verifies return waits for suspend then passenger mode using the test fixture.
     */
    void returnWaitsForSuspendThenPassengerMode();
    /**
     * @brief Verifies return matches both original sequences using the test fixture.
     */
    void returnMatchesBothOriginalSequences();
    /**
     * @brief Verifies speed cycle includes minimum without scaling axes using the test fixture.
     */
    void speedCycleIncludesMinimumWithoutScalingAxes();
    /**
     * @brief Verifies joystick travel is independent of drive speed using the test fixture.
     */
    void joystickTravelIsIndependentOfDriveSpeed();
    /**
     * @brief Verifies mode switch waits for suspend and commits only on confirmation using the test
     * fixture.
     */
    void modeSwitchWaitsForSuspendAndCommitsOnlyOnConfirmation();
    /**
     * @brief Verifies can control requires matching confirmation using the test fixture.
     */
    void canControlRequiresMatchingConfirmation();
    /**
     * @brief Verifies recorded protocol transitions using the test fixture.
     */
    void recordedProtocolTransitions();
    /**
     * @brief Verifies simulated identity on startup using the test fixture.
     */
    void simulatedIdentityOnStartup();
    /**
     * @brief Verifies manual can frame encoding and guards using the test fixture.
     */
    void manualCanFrameEncodingAndGuards();
    /**
     * @brief Verifies explicit neutral takeover and hold using the test fixture.
     */
    void explicitNeutralTakeoverAndHold();
    /**
     * @brief Verifies watchdog never restores old authority using the test fixture.
     */
    void watchdogNeverRestoresOldAuthority();
    /**
     * @brief Verifies limits power and invalid input using the test fixture.
     */
    void limitsPowerAndInvalidInput();
    /**
     * @brief Verifies focus change preserves control and settings using the test fixture.
     */
    void focusChangePreservesControlAndSettings();
    /**
     * @brief Verifies background still requires fresh ui input using the test fixture.
     */
    void backgroundStillRequiresFreshUiInput();
    /**
     * @brief Verifies invalid input stops control using the test fixture.
     */
    void invalidInputStopsControl();
    /**
     * @brief Verifies suspend returns control and preserves registration using the test fixture.
     */
    void suspendReturnsControlAndPreservesRegistration();
    /**
     * @brief Verifies suspension survives power cycle using the test fixture.
     */
    void suspensionSurvivesPowerCycle();
};
