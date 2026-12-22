/**
 * @file RnetDocument.cpp
 * @brief Version-3 r-net document preserving unknown fields and encoded metadata.
 */
#include "RnetDocument.h"
#include "../internal/document/functions.h"
#include "ArchiveReader.h"

namespace rnet {
std::uint16_t RnetDocument::crc16(const std::uint8_t *bytes, std::size_t size,
                                  std::uint16_t initial) {
    auto crc = initial;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= std::uint16_t(bytes[i]) << 8;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = std::uint16_t((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0));
    }
    return crc;
}
} // namespace rnet

namespace rnet {
RnetDocument RnetDocument::read(const Bytes &bytes) {
    if (bytes.size() < 6 || crc16(bytes.data(), 6) != 0)
        throw std::runtime_error("Invalid R-net document header CRC");
    ArchiveReader a(bytes);
    RnetDocument d;
    d.header_version = a.u32();
    a.skip(2);
    if (d.header_version != 3)
        throw std::runtime_error("Only R-net document version 3 is currently supported");
    d.repository_version = a.u32();
    if (d.repository_version != 3 && d.repository_version != 4)
        throw std::runtime_error("Unsupported R-net repository version");
    auto notes = a.count();
    for (std::uint32_t i = 0; i < notes; ++i) {
        auto start = a.position();
        d.comments.push_back(a.string());
        d.encoded_comments.emplace_back(bytes.begin() + start, bytes.begin() + a.position());
    }
    d.metadata = block(a);
    if (d.metadata.size() != 256)
        throw std::runtime_error("Unsupported R-net metadata block size");
    auto count = a.count();
    if (count > 65535)
        throw std::runtime_error("Too many R-net repository files");
    std::set<std::uint64_t> keys;
    for (std::uint32_t i = 0; i < count; ++i) {
        RepositoryFile f;
        f.id = a.u32();
        f.version = a.u32();
        f.field58 = a.u16();
        f.field5a = a.u16();
        f.field5c = a.u32();
        f.data = block(a);
        if (!keys.insert(std::uint64_t(f.id) | (std::uint64_t(f.version) << 32)).second)
            throw std::runtime_error("Duplicate repository file key");
        d.files.push_back(std::move(f));
    }
    if (a.position() != bytes.size())
        throw std::runtime_error("Unexpected trailing document data at " +
                                 std::to_string(a.position()));
    return d;
}
} // namespace rnet

namespace rnet {
Bytes RnetDocument::write() const {
    if (header_version != 3 || (repository_version != 3 && repository_version != 4) ||
        metadata.size() != 256)
        throw std::runtime_error("Unsupported document state");
    Writer w;
    w.u32(header_version);
    auto crc = crc16(w.bytes.data(), w.bytes.size());
    w.u8(crc >> 8);
    w.u8(crc & 255);
    w.u32(repository_version);
    w.count(comments.size());
    for (std::size_t i = 0; i < comments.size(); ++i) {
        if (i < encoded_comments.size() &&
            ArchiveReader(encoded_comments[i]).string() == comments[i])
            w.bytes.insert(w.bytes.end(), encoded_comments[i].begin(), encoded_comments[i].end());
        else
            w.string(comments[i]);
    }
    w.block(metadata);
    w.count(files.size());
    for (auto &f : files) {
        w.u32(f.id);
        w.u32(f.version);
        w.u16(f.field58);
        w.u16(f.field5a);
        w.u32(f.field5c);
        w.block(f.data);
    }
    return w.bytes;
}
} // namespace rnet
