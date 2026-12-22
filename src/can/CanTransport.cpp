/**
 * @file CanTransport.cpp
 * @brief Abstract transport for bounded can request and response exchanges.
 */
#include "CanTransport.h"
#include "../can_reader.h"
#include "../document/RepositoryFile.h"
#include "../document/RepositoryLayout.h"
#include "../document/RepositorySection.h"
#include "../document/RnetDocument.h"

namespace rnet {
CanTransport::~CanTransport() = default;
}
