/**
 * @file RepositoryLayout.cpp
 * @brief Read-only interpretation of the checksummed modern repository payload layout.
 */
#include "RepositoryLayout.h"
#include "../internal/document/functions.h"
#include "ArchiveReader.h"

namespace rnet {
RepositoryLayout RepositoryLayout::read(const Bytes &data) {
    // Original 005c0370 / 005dc4a0: two byte-sized section counts,
    // followed by (instances,stride) pairs. 005e1f10 complements the byte sum.
    ArchiveReader a(data);
    RepositoryLayout result;
    result.checksum = a.u16();
    const std::array<unsigned, 2> counts{a.u8(), a.u8()};
    result.header_size = 4 + 2 * (counts[0] + counts[1]);
    if (result.header_size > data.size())
        throw std::runtime_error("Truncated repository layout header");
    std::uint32_t sum = 0;
    for (std::size_t i = 2; i < result.header_size; ++i)
        sum += data[i];
    if (std::uint16_t(~sum) != result.checksum)
        throw std::runtime_error("Invalid repository layout checksum or legacy payload");
    std::size_t position = result.header_size;
    // Original DAT_00665ba8 contains {1,8}, confirmed in the PE image.
    constexpr unsigned instances[2] = {1, 8};
    for (unsigned group = 0; group < 2; ++group) {
        for (unsigned i = 0; i < counts[group]; ++i) {
            RepositorySection section;
            section.instances = a.u8();
            section.stride = a.u8();
            section.offset = position + result.stride[group];
            result.stride[group] += section.size();
            result.sections[group].push_back(section);
        }
        position += result.stride[group] * instances[group];
    }
    if (position != data.size())
        throw std::runtime_error("Repository layout size does not match payload");
    return result;
}
} // namespace rnet

namespace rnet {
std::size_t RepositoryLayout::offset(unsigned group, unsigned instance, unsigned section) const {
    if (group >= 2 || instance >= (group == 0 ? 1u : 8u) || section >= sections[group].size())
        throw std::runtime_error("Repository section index out of range");
    return sections[group][section].offset + stride[group] * instance;
}
} // namespace rnet
