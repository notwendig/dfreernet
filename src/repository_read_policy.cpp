/**
 * @file repository_read_policy.cpp
 * @brief Repository read policy operations.
 */
#include "repository_read_policy.h"

namespace rnet {
bool repository_read_allowed(std::uint32_t id, const std::uint8_t *data, std::size_t size) {
    if ((id & 0xffff0000) == 0x1e3f0000)
        return size == 0 && (id & 65535) != 0;
    if (id != 0x78f || size != 8 || (data[0] & 15) >= 15 || data[2] || data[3])
        return false;
    std::uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i)
        value |= std::uint32_t(data[4 + i]) << (8 * i);
    unsigned tc = data[0] & 0xf0, odi = data[1];
    if (tc == 0x20)
        return (odi == 0x80 && (value == 0 || value == 0x1f)) || odi == 0x81 ||
               ((odi == 0x84 || odi == 0x85) && value == 0);
    if (tc == 0x40)
        return (odi == 0x80 || odi == 0x86 || odi == 0x89 || odi == 0x8a || odi == 0x8b) &&
               value == 0;
    if (tc == 0x50)
        return odi == 0x8c && (value >> 24) == 64 && (value & 0xffffff) <= 65535 * 8;
    return tc == 0x80 && odi == 0x8c && value == 0;
}
} // namespace rnet

namespace rnet {
bool repository_release_allowed(std::uint32_t id, const std::uint8_t *data, std::size_t size) {
    if (!repository_read_allowed(id, data, size) || size != 8 || id != 0x78f)
        return false;
    for (unsigned i = 4; i < 8; ++i)
        if (data[i])
            return false;
    return ((data[0] & 0xf0) == 0x20 && data[1] == 0x80) ||
           ((data[0] & 0xf0) == 0x80 && data[1] == 0x8c);
}
} // namespace rnet
