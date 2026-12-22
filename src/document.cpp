#include "document/ArchiveReader.h"
/**
 * @file document.cpp
 * @brief Document operations.
 */
#include "document/RepositoryFile.h"
#include "document/RepositoryLayout.h"
#include "document/RepositorySection.h"
#include "document/RnetDocument.h"
#include "internal/document/functions.h"
#include <set>

namespace rnet {
/** @brief Implementation details for rnet::detail_document. */
namespace detail_document {

Bytes block(ArchiveReader &a) {
    auto n = a.count();
    Bytes b;
    b.reserve(n);
    for (std::uint32_t i = 0; i < n; ++i)
        b.push_back(a.u8());
    return b;
}
} // namespace detail_document

using namespace detail_document;

} // namespace rnet
