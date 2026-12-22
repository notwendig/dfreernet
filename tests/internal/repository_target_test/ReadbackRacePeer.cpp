/**
 * @file ReadbackRacePeer.cpp
 * @brief Controller fixture that changes data during write verification.
 */
#include "ReadbackRacePeer.h"
#include "functions.h"

namespace detail_repository_target_test {
ReadbackRacePeer::ReadbackRacePeer(const RepositoryFile &before, const RepositoryFile &after,
                                   std::atomic<bool> &cancel)
    : Peer(before, after, cancel, Peer::Normal) {}

void ReadbackRacePeer::send(const CanFrame &frame) {
    if (frame.id == 0x78f) {
        const unsigned tc = frame.data[0] & 0xf0, odi = frame.data[1];
        const auto value = u32(frame.data);
        if (commits && tc == 0x20 && odi == 0x80 && value == 0x1f) {
            ++acquireAttempts;
            if (!raced && !lateReleaseDenial) {
                raced = true;
                owner = 0x11;
                tx.push_back(frame);
                // Foreign client-1 traffic must not satisfy client-F reads.
                reply(0x41, 0x80);
                reply(0x21, 0x80, 0x11);
                reply(0xcf, 0x80, denial);
                return;
            }
        }
        if (owner == 0x11 && tc == 0x40 && odi == 0x80) {
            ++foreignPolls;
            tx.push_back(frame);
            if (foreignPolls == 3)
                owner = 0;
            reply(0x2f, 0x80, owner);
            return;
        }
        if (owner == 0x11 && tc == 0x20 && odi == 0x80 && value == 0)
            ++foreignReleases;
        // Same ODI/code at the end of an acquired read is not an acquire
        // rejection and must never trigger a second full read attempt.
        if (lateReleaseDenial && commits && acquireAttempts == 1 && tc == 0x20 && odi == 0x80 &&
            value == 0) {
            lateReleaseDenial = false;
            tx.push_back(frame);
            reply(0xcf, 0x80, 0x26);
            return;
        }
    }
    Peer::send(frame);
}
} // namespace detail_repository_target_test
