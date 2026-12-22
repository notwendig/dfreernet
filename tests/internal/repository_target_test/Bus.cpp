/**
 * @file Bus.cpp
 * @brief Test can peer implementing repository ownership and readback behavior.
 */
#include "Bus.h"
#include "functions.h"

namespace detail_repository_target_test {
Bus::Bus(const RepositoryFile &before, const RepositoryFile &after, std::atomic<bool> &cancel)
    : two(before, after, cancel, Peer::Normal), three(before, after, cancel, Peer::Normal) {
    three.node = 3;
}

void Bus::send(const CanFrame &frame) {
    requests.push_back(frame);
    if (readOnly)
        check(repository_read_allowed(frame.id, frame.data.data(), frame.data.size()),
              "Discovery attempted a write");
    if (frame.id == 0x78f) {
        const unsigned node = frame.data.at(0) & 15;
        check(supported_write_node(node), "Unrequested repository node");
        active = node == 2 ? &two : &three;
        if (!(node == 2 ? presentTwo : presentThree)) {
            check(frame.data[0] == (0x40 | node) && frame.data[1] == 0x80,
                  "Absent repository received more than status read");
            if (node == 2 && silentTwo)
                throw CanResponseTimeout();
            replies.push_back(
                {0x790 + node, {0xcf, 0x80, 0, 0, std::uint8_t(statusAbort), 0, 0, 0}});
            return;
        }
        if ((frame.data[0] & 0xf0) == 0x20 && frame.data[1] == 0x81 && u32(frame.data) != 0x10006) {
            active->reply(0xcf, 0x81, 0x25);
            return;
        }
        if (failTransfer && (frame.data[0] & 0xf0) == 0x50)
            throw CanResponseTimeout();
    }
    check(active != nullptr, "Frame without selected peer");
    active->send(frame);
}

bool Bus::receive(CanFrame &frame, unsigned timeout) {
    if (!replies.empty()) {
        frame = replies.front();
        replies.pop_front();
        return true;
    }
    return active && active->receive(frame, timeout);
}
} // namespace detail_repository_target_test
