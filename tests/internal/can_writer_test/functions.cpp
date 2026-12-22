#include "functions.h"

namespace detail_can_writer_test {
void check(bool ok, const char *text) {
    if (!ok)
        throw std::runtime_error(text);
}

std::uint32_t u32(const Bytes &b) {
    std::uint32_t v = 0;
    for (unsigned i = 0; i < 4; ++i)
        v |= unsigned(b.at(i + 4)) << (8 * i);
    return v;
}

std::uint16_t fileCrc(const RepositoryFile &f) {
    Bytes b;
    for (auto v : {f.id, f.version, unsigned(f.data.size())})
        for (unsigned i = 0; i < 4; ++i)
            b.push_back(std::uint8_t(v >> (8 * i)));
    b.insert(b.end(), f.data.begin(), f.data.end());
    return RnetDocument::crc16(b.data(), b.size());
}

void fixCommon(Bytes &b) {
    std::uint32_t sum = 0;
    for (unsigned i = 12; i < 303; ++i)
        sum += b[i];
    auto crc = std::uint16_t(~sum);
    b[10] = crc;
    b[11] = crc >> 8;
}

} // namespace detail_can_writer_test
