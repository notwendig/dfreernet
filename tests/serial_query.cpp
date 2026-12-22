/**
 * @file serial_query.cpp
 * @brief Serial query operations.
 */
#include "internal/serial_query/functions.h"
// Private diagnostic: only the original's C8/C9 identification reads.
// No announce, authentication, heartbeat, session lock, power or write command.
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <poll.h>
#include <stdexcept>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>

/** @brief Implementation details for detail_serial_query. */

using namespace detail_serial_query;

/**
 * @brief Runs this command-line tool or application event loop.
 * @param argc Number of command-line arguments.
 * @param argv Command-line argument vector; entries remain owned by the caller.
 * @return Exit status: zero on success, nonzero on failure.
 */
int main(int argc, char **argv) {
    try {
        if (argc != 2 || std::strlen(argv[1]) >= IFNAMSIZ)
            throw std::runtime_error("Usage: rnet_serial_query INTERFACE");
        Query query;
        query.fd = socket(PF_CAN, SOCK_RAW | SOCK_NONBLOCK, CAN_RAW);
        if (query.fd < 0)
            throw std::runtime_error("Cannot open SocketCAN");
        ifreq request{};
        std::strcpy(request.ifr_name, argv[1]);
        if (ioctl(query.fd, SIOCGIFINDEX, &request) < 0)
            throw std::runtime_error("Unknown CAN interface");
        sockaddr_can address{};
        address.can_family = AF_CAN;
        address.can_ifindex = request.ifr_ifindex;
        if (bind(query.fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)))
            throw std::runtime_error("Cannot bind CAN interface");
        unsigned found = 0;
        for (unsigned node = 0; node < 15; ++node) {
            unsigned low = 0, high = 0;
            if (query.read(node, 0xc8, low)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
                if (query.read(node, 0xc9, high)) {
                    std::printf("DIME node=%u raw=%08X%08X\n", node, high, low);
                    ++found;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        if (query.have_heartbeat) {
            std::printf("JSM_HEARTBEAT raw=");
            for (auto byte : query.heartbeat)
                std::printf("%02X", byte);
            std::printf("\n");
        }
        std::printf("COMPLETE identification_pairs=%u\n", found);
        return 0;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "FAILED: %s\n", error.what());
        return 1;
    }
}
