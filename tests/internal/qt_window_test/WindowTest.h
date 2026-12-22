/**
 * @file WindowTest.h
 * @brief Window test.
 */
#pragma once
#include "types.h"
#include <memory>

namespace rnet::qt {
/**
 * @brief Regression fixture for window.
 */
class WindowTest final : public QObject {
    Q_OBJECT
    /**
     * @brief Temp retained by this instance.
     */
    QTemporaryDir temp_;
    /**
     * @brief Root retained by this instance.
     */
    QString root_ = QString::fromUtf8(RNET_SOURCE_DIR);
    /**
     * @brief Fixture retained by this instance.
     */
    QString fixture_ = root_ + "/tests/fixtures/user-documents/CS16110708.R-net";
    /**
     * @brief Verifies make using the test fixture.
     * @return The make result.
     */
    std::unique_ptr<Window> make();
    /**
     * @brief Verifies first speed using the test fixture.
     * @param w W supplied by the caller.
     * @return The first speed result.
     */
    static int firstSpeed(Window &w);
  private slots:
    /**
     * @brief Verifies can frame table average using the test fixture.
     */
    void canFrameTableAverage();
    /**
     * @brief Verifies can frame table sort using the test fixture.
     */
    void canFrameTableSort();
    /**
     * @brief Verifies can view preferences restore using the test fixture.
     */
    void canViewPreferencesRestore();
    /**
     * @brief Verifies profile table switch and edit using the test fixture.
     */
    void profileTableSwitchAndEdit();
    /**
     * @brief Verifies init test case using the test fixture.
     */
    void initTestCase();
    /**
     * @brief Verifies language default and preference using the test fixture.
     */
    void languageDefaultAndPreference();
    /**
     * @brief Verifies german startup and standard buttons using the test fixture.
     */
    void germanStartupAndStandardButtons();
    /**
     * @brief Verifies live language switch preserves document and ui state using the test fixture.
     */
    void liveLanguageSwitchPreservesDocumentAndUiState();
    /**
     * @brief Verifies unread catalog rows are filtered gray and never editable using the test
     * fixture.
     */
    void unreadCatalogRowsAreFilteredGrayAndNeverEditable();
    /**
     * @brief Verifies colored dongle status tracks roles and language using the test fixture.
     */
    void coloredDongleStatusTracksRolesAndLanguage();
    /**
     * @brief Verifies elevated menu requires warning and does not persist using the test fixture.
     */
    void elevatedMenuRequiresWarningAndDoesNotPersist();
    /**
     * @brief Verifies catalog and search using the test fixture.
     */
    void catalogAndSearch();
    /**
     * @brief Verifies read write file through toolbar using the test fixture.
     */
    void readWriteFileThroughToolbar();
    /**
     * @brief Verifies groups contain only read values using the test fixture.
     */
    void groupsContainOnlyReadValues();
    /**
     * @brief Verifies blink cannot arm without current heartbeat using the test fixture.
     */
    void blinkCannotArmWithoutCurrentHeartbeat();
    /**
     * @brief Verifies rnet clock status shows fresh time and stale state using the test fixture.
     */
    void rnetClockStatusShowsFreshTimeAndStaleState();
    /**
     * @brief Verifies rnet clock status colors track host difference using the test fixture.
     */
    void rnetClockStatusColorsTrackHostDifference();
    /**
     * @brief Verifies rnet date status matches host date using the test fixture.
     */
    void rnetDateStatusMatchesHostDate();
    /**
     * @brief Verifies rnet clock set on private vcan using the test fixture.
     */
    void rnetClockSetOnPrivateVcan();
    /**
     * @brief Verifies persistent settings and passive status widget using the test fixture.
     */
    void persistentSettingsAndPassiveStatusWidget();
    /**
     * @brief Verifies original controller read menu enabled and routes to read dialog using the
     * test fixture.
     */
    void originalControllerReadMenuEnabledAndRoutesToReadDialog();
    /**
     * @brief Verifies clock menu opens settings without sending using the test fixture.
     */
    void clockMenuOpensSettingsWithoutSending();
    /**
     * @brief Verifies distance menu opens without sending using the test fixture.
     */
    void distanceMenuOpensWithoutSending();
    /**
     * @brief Verifies system timers menu shows read only dialog using the test fixture.
     */
    void systemTimersMenuShowsReadOnlyDialog();
    /**
     * @brief Verifies diagnostics menu opens dialog using the test fixture.
     */
    void diagnosticsMenuOpensDialog();
    /**
     * @brief Verifies system logs menu reads power module entries using the test fixture.
     */
    void systemLogsMenuReadsPowerModuleEntries();
    /**
     * @brief Verifies distance menu shows received values using the test fixture.
     */
    void distanceMenuShowsReceivedValues();
    /**
     * @brief Verifies distance clear matches original zero length frame using the test fixture.
     */
    void distanceClearMatchesOriginalZeroLengthFrame();
    /**
     * @brief Verifies one socket feeds all widgets and clock send using the test fixture.
     */
    void oneSocketFeedsAllWidgetsAndClockSend();
    /**
     * @brief Verifies clock settings manual time needs no stationary prompt using the test fixture.
     */
    void clockSettingsManualTimeNeedsNoStationaryPrompt();
    /**
     * @brief Verifies typed editors validate original mappings using the test fixture.
     */
    void typedEditorsValidateOriginalMappings();
    /**
     * @brief Verifies inline raw value editor commit cancel and bounds using the test fixture.
     */
    void inlineRawValueEditorCommitCancelAndBounds();
    /**
     * @brief Verifies acknowledged write without readback stays unverified using the test fixture.
     */
    void acknowledgedWriteWithoutReadbackStaysUnverified();
    /**
     * @brief Verifies changed values and controller write guards using the test fixture.
     */
    void changedValuesAndControllerWriteGuards();
    /**
     * @brief Verifies vcan controller write using the test fixture.
     */
    void vcanControllerWrite();
    /**
     * @brief Verifies access column filters all levels using the test fixture.
     */
    void accessColumnFiltersAllLevels();
    /**
     * @brief Verifies actual menu mouse selection using the test fixture.
     */
    void actualMenuMouseSelection();
    /**
     * @brief Verifies roundtrip edit undo and atomic save using the test fixture.
     */
    void roundtripEditUndoAndAtomicSave();
    /**
     * @brief Verifies edit button uses table delegate using the test fixture.
     */
    void editButtonUsesTableDelegate();
    /**
     * @brief Verifies pid68 boolean edit remains local using the test fixture.
     */
    void pid68BooleanEditRemainsLocal();
    /**
     * @brief Verifies file protection and failed open using the test fixture.
     */
    void fileProtectionAndFailedOpen();
    /**
     * @brief Verifies close cancel preserves dirty document using the test fixture.
     */
    void closeCancelPreservesDirtyDocument();
    /**
     * @brief Verifies repository resources and csv using the test fixture.
     */
    void repositoryResourcesAndCsv();
    /**
     * @brief Verifies actual snapshot preserves opaque files using the test fixture.
     */
    void actualSnapshotPreservesOpaqueFiles();
    /**
     * @brief Verifies configuration on private vcan using the test fixture.
     */
    void configurationOnPrivateVcan();
    /**
     * @brief Verifies monitor on private vcan using the test fixture.
     */
    void monitorOnPrivateVcan();
};
} // namespace rnet::qt
