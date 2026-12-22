/**
 * @file values.h
 * @brief Values operations.
 */
#pragma once

namespace rnet {
struct DocumentValue;

struct ParameterChoice;
} // namespace rnet

#include "access.h"
#include "catalog/ParameterCatalog.h"
#include "catalog/ParameterDefinition.h"
#include "catalog/PredefinedEditor.h"
#include "catalog/StorageGroup.h"
#include "catalog/StorageItem.h"
#include "catalog/StorageMap.h"
#include "catalog/StorageSection.h"
#include "document/DocumentValue.h"
#include "document/ParameterChoice.h"
#include "document/RepositoryFile.h"
#include "document/RepositoryLayout.h"
#include "document/RepositorySection.h"
#include "document/RnetDocument.h"

namespace rnet {

// Validates all modern payload checksums and known file versions before mapping
// stored bytes. Numeric values are raw storage values, without UI conversions.
// Supplying warnings permits unknown versions to remain opaque; every skipped
// file is reported. Known versions with corrupt content are always rejected.
/**
 * @brief Validates known repository layouts before decoding their stored parameter values.
 * @param doc Doc supplied by the caller.
 * @param catalog Catalog supplied by the caller.
 * @param warnings Warnings supplied by the caller.
 * @return The read values result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::vector<DocumentValue> read_values(const RnetDocument &doc, const ParameterCatalog &catalog,
                                       std::vector<std::string> *warnings = nullptr);
// Replay every changed mapped value under the chosen access level; reject any
// other byte changes, including unknown versions and document metadata.
/**
 * @brief Rejects changes outside the permitted mapped values and access level.
 * @param before Original verified document or repository entry.
 * @param after Requested replacement document or repository entry.
 * @param catalog Catalog supplied by the caller.
 * @param level Level supplied by the caller.
 * @return The controller write plan result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::vector<std::size_t> controller_write_plan(const RnetDocument &before,
                                               const RnetDocument &after,
                                               const ParameterCatalog &catalog, AccessLevel level);

/**
 * @brief Returns the parameter choices value.
 * @param p P supplied by the caller.
 * @param v Value to encode or apply.
 * @param catalog Catalog supplied by the caller.
 * @return The parameter choices result.
 */
std::vector<ParameterChoice> parameter_choices(const ParameterDefinition &p, const DocumentValue &v,
                                               const ParameterCatalog &catalog);
/**
 * @brief Returns the supports direct edit value.
 * @param p P supplied by the caller.
 * @param value Value to read, display or apply.
 * @param catalog Catalog supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool supports_direct_edit(const ParameterDefinition &p, const DocumentValue &value,
                          const ParameterCatalog *catalog = nullptr);
// Encodes and validates one value without changing a document (also used by UI editors).
/**
 * @brief Encodes parameter value.
 * @param p P supplied by the caller.
 * @param value Value to read, display or apply.
 * @param text Input or display text.
 * @param catalog Catalog supplied by the caller.
 * @return The encode parameter value result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
Bytes encode_parameter_value(const ParameterDefinition &p, const DocumentValue &value,
                             const std::u16string &text, const ParameterCatalog &catalog);
// Edits mapped writable numeric/text storage. Integer fields accept raw values
// independently of the original UI editor and display conversion; verified
// discrete value maps still constrain input. Unknown file versions and opaque
// text types remain unchanged. Updates the group checksum.
/**
 * @brief Returns the edit value value.
 * @param doc Doc supplied by the caller.
 * @param catalog Catalog supplied by the caller.
 * @param requested Requested supplied by the caller.
 * @param text Input or display text.
 * @param level Level supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
bool edit_value(RnetDocument &doc, const ParameterCatalog &catalog, const DocumentValue &requested,
                const std::u16string &text, AccessLevel level = AccessLevel::OEM);
} // namespace rnet
