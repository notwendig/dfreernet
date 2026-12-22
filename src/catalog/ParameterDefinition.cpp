/**
 * @file ParameterDefinition.cpp
 * @brief Catalog definition of a parameter, its type, bounds and presentation metadata.
 */

#include "ParameterDefinition.h"
#include "../document/ArchiveReader.h"

namespace rnet {
const std::u16string &ParameterDefinition::name() const {
    return texts[2];
}

const std::u16string &ParameterDefinition::help() const {
    return texts[5];
}

std::uint32_t ParameterDefinition::storage_width() const {
    return metadata[12];
}
} // namespace rnet
