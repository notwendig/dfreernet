/**
 * @file StandaloneTest.h
 * @brief Standalone test.
 */
#pragma once
#include "types.h"

/**
 * @brief Regression fixture for standalone.
 */
class StandaloneTest final : public QObject {
    Q_OBJECT
  private slots:
    /**
     * @brief Verifies empty parameter view explains access and search and new read clears search
     * using the test fixture.
     */
    void emptyParameterViewExplainsAccessAndSearchAndNewReadClearsSearch();
    /**
     * @brief Verifies all mapped writable fields have an editor using the test fixture.
     */
    void allMappedWritableFieldsHaveAnEditor();
    /**
     * @brief Verifies custom integer and bitmask fields roundtrip without other changes using the
     * test fixture.
     */
    void customIntegerAndBitmaskFieldsRoundtripWithoutOtherChanges();
    /**
     * @brief Verifies scaled integer editors use validated stored raw values using the test
     * fixture.
     */
    void scaledIntegerEditorsUseValidatedStoredRawValues();
    /**
     * @brief Verifies catalog import is transactional and does not replace bundled data using the
     * test fixture.
     */
    void catalogImportIsTransactionalAndDoesNotReplaceBundledData();
    /**
     * @brief Verifies embedded assets and document editing using the test fixture.
     */
    void embeddedAssetsAndDocumentEditing();
};
