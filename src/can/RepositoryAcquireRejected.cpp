/**
 * @file RepositoryAcquireRejected.cpp
 * @brief Refused ownership acquisition that must not release another client’s repository.
 */
#include "RepositoryAcquireRejected.h"
#include "../can_reader.h"
#include "../document/RepositoryFile.h"
#include "../document/RepositoryLayout.h"
#include "../document/RepositorySection.h"
#include "../document/RnetDocument.h"

namespace rnet {
RepositoryAcquireRejected::RepositoryAcquireRejected(unsigned object, std::uint32_t abort)
    : PopRejected(object, abort) {}
} // namespace rnet
