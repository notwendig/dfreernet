/**
 * @file configuration_labels.h
 * @brief Configuration labels operations.
 */
#pragma once
#include "document/DocumentValue.h"
#include "document/ParameterChoice.h"
#include "values.h"
#include <QJsonObject>

namespace rnet {
/**
 * @brief Returns the configuration labels value.
 * @param values Values supplied by the caller.
 * @param catalog Catalog supplied by the caller.
 * @return The configuration labels result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
QJsonObject configuration_labels(const std::vector<DocumentValue> &values,
                                 const ParameterCatalog &catalog);
/**
 * @brief Returns the configuration labels value.
 * @param document Document supplied by the caller.
 * @param catalog Catalog supplied by the caller.
 * @return The configuration labels result.
 * @throws std::runtime_error If input validation or the underlying operation fails.
 */
QJsonObject configuration_labels(const RnetDocument &document, const ParameterCatalog &catalog);
} // namespace rnet
