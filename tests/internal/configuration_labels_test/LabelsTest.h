/**
 * @file LabelsTest.h
 * @brief Labels test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for labels.
 */
class LabelsTest : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies cjsm softkeys keep mode indices timing and disable flags using the test
     * fixture.
     */
    void cjsmSoftkeysKeepModeIndicesTimingAndDisableFlags();
    /**
     * @brief Verifies ics icon order controls availability without inventing pictures using the
     * test fixture.
     */
    void icsIconOrderControlsAvailabilityWithoutInventingPictures();
    /**
     * @brief Verifies ics available functions exclude missing and manual axes despite icon order
     * using the test fixture.
     */
    void icsAvailableFunctionsExcludeMissingAndManualAxesDespiteIconOrder();
    /**
     * @brief Verifies seat graphic masks use one family and preserve zero using the test fixture.
     */
    void seatGraphicMasksUseOneFamilyAndPreserveZero();
    /**
     * @brief Verifies active seat configuration is separate from picture masks using the test
     * fixture.
     */
    void activeSeatConfigurationIsSeparateFromPictureMasks();
    /**
     * @brief Verifies configured names use their actual instance indices using the test fixture.
     */
    void configuredNamesUseTheirActualInstanceIndices();
    /**
     * @brief Verifies duplicate conflict does not select an arbitrary name using the test fixture.
     */
    void duplicateConflictDoesNotSelectAnArbitraryName();
    /**
     * @brief Verifies read only policy never permits controller writes using the test fixture.
     */
    void readOnlyPolicyNeverPermitsControllerWrites();
};
