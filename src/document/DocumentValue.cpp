/**
 * @file DocumentValue.cpp
 * @brief Stored parameter value with its repository position and decoded representation.
 */
#include "DocumentValue.h"
#include "../catalog/ParameterCatalog.h"
#include "../catalog/ParameterDefinition.h"
#include "../catalog/PredefinedEditor.h"
#include "../catalog/StorageGroup.h"
#include "../catalog/StorageItem.h"
#include "../catalog/StorageMap.h"
#include "../catalog/StorageSection.h"
#include "../values.h"
#include "RepositoryFile.h"
#include "RepositoryLayout.h"
#include "RepositorySection.h"
#include "RnetDocument.h"
