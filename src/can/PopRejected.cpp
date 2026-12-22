/**
 * @file PopRejected.cpp
 * @brief Controller rejection carrying the pop object identifier and abort code.
 */
#include "PopRejected.h"
#include "../can_reader.h"
#include "../document/RepositoryFile.h"
#include "../document/RepositoryLayout.h"
#include "../document/RepositorySection.h"
#include "../document/RnetDocument.h"

namespace rnet {
PopRejected::PopRejected(unsigned object, std::uint32_t abort)
    : std::runtime_error("POP object " + std::to_string(object) +
                         " rejected: " + std::to_string(abort)),
      odi(object), code(abort) {}
} // namespace rnet
