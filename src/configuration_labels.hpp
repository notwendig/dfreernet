#pragma once
#include "values.hpp"
#include <QJsonObject>
namespace rnet {
QJsonObject configuration_labels(const std::vector<DocumentValue> &values,const ParameterCatalog &catalog);
QJsonObject configuration_labels(const RnetDocument &document,const ParameterCatalog &catalog);
}
