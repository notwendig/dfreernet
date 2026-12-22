/**
 * @file Query.cpp
 * @brief Bounded serial-number query progress and expected reply.
 */
#include "Query.h"
#include "functions.h"

namespace detail_serial_query {
Query::~Query() {
    if (fd >= 0)
        close(fd);
}

bool Query::read(unsigned node, unsigned odi, unsigned &value) {
    if (node >= 15 || (odi != 0xc8 && odi != 0xc9))
        throw std::runtime_error("Identification-only query rejected");
    can_frame request{};
    request.can_id = 0x78f;
    request.can_dlc = 8;
    request.data[0] = 0x40 | node;
    request.data[1] = odi;
    if (write(fd, &request, sizeof(request)) != sizeof(request))
        throw std::runtime_error("CAN identification request failed");
    std::printf("TX 78F#%02XC%X000000000000\n", 0x40 | node, odi & 15);
    std::fflush(stdout);
    auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds(300);
    while (std::chrono::steady_clock::now() < end) {
        pollfd wait{fd, POLLIN, 0};
        int ready = poll(&wait, 1, 20);
        if (ready < 0 || wait.revents & (POLLERR | POLLHUP | POLLNVAL))
            throw std::runtime_error("CAN receive failed");
        if (!ready)
            continue;
        can_frame reply{};
        if (::read(fd, &reply, sizeof(reply)) != sizeof(reply))
            continue;
        if (reply.can_id == 0xe && reply.can_dlc == 8) {
            std::memcpy(heartbeat.data(), reply.data, 8);
            have_heartbeat = true;
        }
        if (reply.can_id != 0x790 + node || reply.can_dlc != 8 || reply.data[1] != odi ||
            reply.data[2] || reply.data[3])
            continue;
        if (reply.data[0] != 0x2f) {
            std::printf("NODE %u ODI %02X REJECTED TC=%02X\n", node, odi, reply.data[0]);
            return false;
        }
        value = 0;
        for (unsigned i = 0; i < 4; ++i)
            value |= unsigned(reply.data[4 + i]) << (8 * i);
        std::printf("RX %03X#", reply.can_id);
        for (auto byte : reply.data)
            std::printf("%02X", byte);
        std::printf("\n");
        return true;
    }
    std::printf("NODE %u ODI %02X NO_REPLY\n", node, odi);
    return false;
}
} // namespace detail_serial_query
