/**
 * @file CanResponseTimeout.cpp
 * @brief Failure indicating that no matching can response arrived before its deadline.
 */
#include "CanResponseTimeout.h"
#include "../can_reader.h"
#include "../document/RepositoryFile.h"
#include "../document/RepositoryLayout.h"
#include "../document/RepositorySection.h"
#include "../document/RnetDocument.h"

namespace rnet {
CanResponseTimeout::CanResponseTimeout() : std::runtime_error("CAN response timed out") {}
} // namespace rnet
