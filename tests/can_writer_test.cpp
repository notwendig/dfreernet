/**
 * @file can_writer_test.cpp
 * @brief Can writer test operations.
 */
#include "../src/can/CanPid68Writer.h"
#include "../src/can/CanRepositoryWriter.h"
#include "../src/can/ControllerReadbackError.h"
#include "../src/can/Pid68ProgramResult.h"
#include "../src/can_writer.h"
#include "internal/can_writer_test/functions.h"
#include <algorithm>
#include <deque>
#include <iostream>
#include <thread>
using namespace rnet;
/** @brief Implementation details for detail_can_writer_test. */

using namespace detail_can_writer_test;

// namespace
/**
 * @brief Runs this command-line tool or application event loop.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument vector; entries remain owned by the caller.
 * @return Exit status: zero on success, nonzero on failure.
 */
int main(int argc, char **argv) {
    try {
        check(argc == 2, "fixture required");
        RepositoryFile before;
        before.id = 0x10006;
        before.version = 22;
        before.data = read_file(argv[1]);
        auto after = before;
        after.data[16] = 1;
        fixCommon(after.data);
        validate_pid68_change(before, after);
        for (auto mode :
             {Peer::Normal, Peer::Busy, Peer::RejectBuffer, Peer::BadReady, Peer::CancelMidway,
              Peer::BadStagedCrc, Peer::LostCommitAck, Peer::BadReadback, Peer::NonzeroAttributes,
              Peer::BusyAfterCommit, Peer::Busy18AfterCommit}) {
            std::atomic<bool> cancelled{false};
            Peer peer(before, after, cancelled, mode);
            CanPid68Writer writer(peer, cancelled);
            bool backed = false, success = false;
            try {
                auto r = writer.program(before, after, [&](const auto &, const auto &) {
                    check(!peer.allocations, "download before backup");
                    backed = true;
                });
                check(r.readback_verified && r.readback.data == after.data, "false success");
                success = true;
            } catch (const std::runtime_error &) {
            }
            bool expected = mode == Peer::Normal || mode == Peer::LostCommitAck ||
                            mode == Peer::BusyAfterCommit || mode == Peer::Busy18AfterCommit;
            check(success == expected, "unexpected scenario result");
            if (expected) {
                if (mode == Peer::BusyAfterCommit || mode == Peer::Busy18AfterCommit)
                    check(peer.settlePolls >= 4, "post-commit busy status not polled");
                check(backed && peer.commits == 1 && peer.file.data == after.data,
                      "write/result mismatch");
            } else if (mode != Peer::BadReadback) {
                check(!peer.commits && peer.file.data == before.data,
                      "failed precommit path changed controller");
            }
            if (mode == Peer::Busy)
                check(peer.owner == 7 && !peer.allocations, "touched another owner");
            else
                check(peer.owner == 0 && !peer.writing, "ownership/SlotWrite left enabled");
        }
        {
            std::atomic<bool> c{false};
            Peer peer(before, after, c, Peer::Normal);
            auto bad = after;
            bad.data[17] ^= 1;
            fixCommon(bad.data);
            bool denied = false;
            try {
                CanPid68Writer(peer, c).program(before, bad, [](auto &, auto &) {});
            } catch (const std::runtime_error &) {
                denied = true;
            }
            check(denied && peer.tx.empty(), "unrequested plan transmitted");
        }
        {
            std::atomic<bool> c{false};
            Peer peer(before, after, c, Peer::Normal);
            peer.file.data[17] ^= 1;
            fixCommon(peer.file.data);
            bool denied = false;
            try {
                CanPid68Writer(peer, c).program(before, after, [](auto &, auto &) {});
            } catch (const std::runtime_error &) {
                denied = true;
            }
            check(denied && !peer.allocations && peer.owner == 0, "stale plan reached write");
        }
        {
            std::atomic<bool> c{false};
            Peer peer(before, after, c, Peer::Normal);
            bool denied = false;
            try {
                CanPid68Writer(peer, c).program(
                    before, after, [](auto &, auto &) { throw std::runtime_error("disk full"); });
            } catch (const std::runtime_error &) {
                denied = true;
            }
            check(denied && !peer.allocations && peer.owner == 0, "backup failure reached write");
        }
        {
            std::atomic<bool> c{false};
            Peer peer(after, after, c, Peer::Normal);
            auto r = CanPid68Writer(peer, c).program(after, after, [](auto &, auto &) {});
            check(r.readback_verified && !r.changed && !peer.commits && !peer.allocations &&
                      peer.owner == 0,
                  "already-set case wrote data");
        }
        std::cout << "PASS: bounded PID68 writer; original buffer flow; exact "
                     "bytes/CRC/readback; busy/stale/backup/reject/cancel/bad "
                     "CRC/readback/ACK-loss/no-op cases; no automatic write retry\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
