/**
 * @file RepositorySection.cpp
 * @brief Offset, instance count and stride of one modern repository section.
 */

#include "RepositorySection.h"
#include "ArchiveReader.h"

namespace rnet {
std::size_t RepositorySection::size() const {
    return std::size_t(instances) * stride;
}
} // namespace rnet
