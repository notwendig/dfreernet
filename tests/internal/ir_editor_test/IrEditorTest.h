/**
 * @file IrEditorTest.h
 * @brief Ir editor test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for ir editor.
 */
class IrEditorTest : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies pulse encoding using the test fixture.
     */
    void pulseEncoding();
    /**
     * @brief Verifies document round trip using the test fixture.
     */
    void documentRoundTrip();
    /**
     * @brief Verifies invalid files using the test fixture.
     */
    void invalidFiles();
    /**
     * @brief Verifies deletion preserves references using the test fixture.
     */
    void deletionPreservesReferences();
    /**
     * @brief Verifies scrolled command remains visible using the test fixture.
     */
    void scrolledCommandRemainsVisible();
    /**
     * @brief Verifies local save and ui edit using the test fixture.
     */
    void localSaveAndUiEdit();
};
