/**
 * @file Peer.cpp
 * @brief In-memory controller peer used to verify write protocol behavior.
 */
#include "Peer.h"
#include "functions.h"

namespace detail_can_writer_test {
Peer::Peer(const RepositoryFile &a, const RepositoryFile &b, std::atomic<bool> &c, Mode m)
    : mode(m), file(a), before(a), desired(b), cancel(c) {
    if (m == Busy)
        owner = 7;
}

void Peer::reply(unsigned tc, unsigned odi, unsigned value) {
    Bytes data{std::uint8_t(tc), std::uint8_t(odi), 0, 0};
    for (unsigned i = 0; i < 4; ++i)
        data.push_back(value >> (8 * i));
    queue.push_back({0x790 + node, data});
}

void Peer::readWindow() {
    for (unsigned count = 0; count < 64 && readOffset < file.data.size(); ++count) {
        auto n = std::min<std::size_t>(8, file.data.size() - readOffset);
        bool last = readOffset + n == file.data.size();
        queue.push_back(
            {((0x790u + node) << 18) | (last ? 0x30000u : 0x20000u) | readSeq,
             Bytes(file.data.begin() + readOffset, file.data.begin() + readOffset + n)});
        readOffset += n;
        ++readSeq;
    }
}

void Peer::send(const CanFrame &f) {
    tx.push_back(f);
    if ((f.id & 0xffff0000) == 0x1e3f0000) {
        check((f.id & 65535) == readSeq - 1, "bad read ACK");
        if (readOffset < file.data.size())
            readWindow();
        else
            reply(0x8f, 0x8c, RnetDocument::crc16(file.data.data(), file.data.size()));
        return;
    }
    if ((f.id & 0xffff0000) == 0x1e3c0000 || (f.id & 0xffff0000) == 0x1e3d0000) {
        check(writing && allocated, "write segment without buffer");
        check((f.id & 65535) == writeSeq, "bad write sequence");
        auto offset = std::size_t(writeSeq - 1) * 8;
        auto n = std::min<std::size_t>(8, desired.data.size() - offset);
        check(f.data == Bytes(desired.data.begin() + offset, desired.data.begin() + offset + n),
              "changed unrequested payload");
        bool last = offset + n == desired.data.size();
        check(bool(f.id & 0x10000) == last, "bad write last marker");
        staged.insert(staged.end(), f.data.begin(), f.data.end());
        if (mode == CancelMidway && writeSeq == 4)
            cancel = true;
        if (last || writeSeq % 64 == 0)
            queue.push_back({((0x790u + node) << 18) | 0x10000, {}});
        ++writeSeq;
        return;
    }
    check(f.id == 0x78f && f.data.size() == 8 && (f.data[0] & 15) == node,
          "unexpected non-POP request");
    unsigned tc = f.data[0] & 0xf0, odi = f.data[1], v = u32(f.data);
    if (tc == 0x40 && odi == 0x80) {
        if ((mode == BusyAfterCommit || mode == Busy18AfterCommit) && commits && owner == 0 &&
            settlePolls++ < 3) {
            reply(0x2f, odi, mode == Busy18AfterCommit && settlePolls < 3 ? 18 : 16);
            return;
        }
        reply(0x2f, odi, owner);
        return;
    }
    if (tc == 0x20 && odi == 0x80) {
        check(v == 0 || v == 0x1f, "bad owner");
        if (v == 0)
            check(!writing, "release with SlotWrite enabled");
        owner = v;
        reply(0x4f, odi);
        return;
    }
    check(owner == 0x1f, "transaction without ownership");
    if (tc == 0x20 && odi == 0x81) {
        check(v == 0x10006, "unrequested real file selected");
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x20 && odi == 0x84) {
        check(v <= 1, "bad SlotWrite");
        writing = v;
        if (!v)
            allocated = false;
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x20 && odi == 0x85) {
        check(v == 0, "bad location");
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x40 && odi == 0x89) {
        reply(0x2f, odi, file.version);
        return;
    }
    if (tc == 0x40 && odi == 0x86) {
        reply(0x2f, odi, file.data.size());
        return;
    }
    if (tc == 0x40 && odi == 0x8a) {
        reply(0x2f, odi, mode == NonzeroAttributes ? 1 : 0);
        return;
    }
    if (tc == 0x40 && odi == 0x8b) {
        auto crc = allocated && typeSet ? fileCrc(desired) : fileCrc(file);
        if (mode == BadStagedCrc && allocated && typeSet)
            crc ^= 1;
        reply(0x2f, odi, crc);
        return;
    }
    if (tc == 0x50 && odi == 0x8c) {
        check(!writing && v == (623u | 0x40000000u), "bad read start");
        readOffset = 0;
        readSeq = 1;
        reply(0xf, odi, 623);
        readWindow();
        return;
    }
    if (tc == 0x80 && odi == 0x8c) {
        if (writing) {
            check(staged == desired.data, "incomplete download end");
            check(v == RnetDocument::crc16(staged.data(), staged.size()), "bad sent data CRC");
            reply(0x8f, odi);
        } else
            check(v == 0, "bad read finish");
        return;
    }
    if (tc == 0x20 && odi == 0x82) {
        check(v == 623 && !writing, "bad buffer allocation");
        ++allocations;
        if (mode == RejectBuffer) {
            reply(0xcf, odi, 0x20);
            return;
        }
        allocated = true;
        versionSet = typeSet = attributesSet = false;
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x10 && odi == 0x8c) {
        check(allocated && writing && v == 623, "bad download request");
        staged.clear();
        writeSeq = 1;
        reply(0x4f, odi, (mode == BadReady ? 624 : 623) | 0x40000000u);
        return;
    }
    if (tc == 0x20 && odi == 0x89) {
        check(staged == desired.data && v == 22, "bad version");
        versionSet = true;
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x20 && odi == 0x88) {
        check(versionSet && v == 0x10006, "bad source key");
        typeSet = true;
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x20 && odi == 0x8a) {
        check(typeSet && v == 0, "changed attributes");
        attributesSet = true;
        reply(0x4f, odi);
        return;
    }
    if (tc == 0x20 && odi == 0x8f) {
        check(attributesSet && v == fileCrc(desired), "bad commit");
        ++commits;
        file = mode == BadReadback ? before : desired;
        if (mode == LostCommitAck)
            throw std::runtime_error("simulated lost commit ACK");
        reply(0x4f, odi);
        return;
    }
    throw std::runtime_error("Unexpected/unauthorized request in fake repository");
}

bool Peer::receive(CanFrame &f, unsigned) {
    if (queue.empty()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        return false;
    }
    f = queue.front();
    queue.pop_front();
    return true;
}
} // namespace detail_can_writer_test
