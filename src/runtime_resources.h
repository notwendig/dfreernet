/**
 * @file runtime_resources.h
 * @brief Runtime resources operations.
 */
#pragma once
#include "pe/MenuItem.h"
#include "pe/TextResource.h"
#include "pe_image.h"
#include <map>
#include "catalog/ParameterCatalog.h"
#include "catalog/ParameterDefinition.h"
#include "catalog/PredefinedEditor.h"
#include "catalog/StorageGroup.h"
#include "catalog/StorageItem.h"
#include "catalog/StorageMap.h"
#include "catalog/StorageSection.h"

namespace rnet {
// Immutable, verified project resources embedded in every native helper.
/**
 * @brief Returns the bundled catalog bytes value.
 * @return The bundled catalog bytes result.
 */
const Bytes &bundled_catalog_bytes();
/**
 * @brief Returns the bundled catalog value.
 * @return The bundled catalog result.
 */
ParameterCatalog bundled_catalog();
/**
 * @brief Reads catalog database.
 * @param path Input or destination filesystem path.
 * @return The read catalog database result.
 */
ParameterCatalog read_catalog_database(const std::filesystem::path &path);
/**
 * @brief Performs write catalog database for the current operation.
 * @param plain Plain supplied by the caller.
 * @param path Input or destination filesystem path.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
void write_catalog_database(const Bytes &plain, const std::filesystem::path &path);
/**
 * @brief Returns the bundled default document value.
 * @return The bundled default document result.
 */
const Bytes &bundled_default_document();
/**
 * @brief Returns the bundled menus value.
 * @return The bundled menus result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
std::vector<MenuItem> bundled_menus();
/**
 * @brief Returns the bundled text resources value.
 * @return The bundled text resources result.
 */
std::vector<TextResource> bundled_text_resources();
/**
 * @brief Returns the bundled module names value.
 * @return The bundled module names result.
 */
std::map<std::uint32_t, std::u16string> bundled_module_names();

namespace assets { /**
                    * @brief Returns the database value.
                    * @return The database result.
                    */
Bytes database();  /**
                    * @brief Returns the catalog value.
                    * @return The catalog result.
                    */
Bytes catalog();   /**
                    * @brief Returns the document value.
                    * @return The document result.
                    */
Bytes document();  /**
                    * @brief Returns the seed value.
                    * @return The seed result.
                    */
Bytes seed();      /**
                    * @brief Returns the menu value.
                    * @return The menu result.
                    */
Bytes menu();      /**
                    * @brief Returns the texts value.
                    * @return The texts result.
                    */
Bytes texts();
} // namespace assets
} // namespace rnet
