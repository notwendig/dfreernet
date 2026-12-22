/**
 * @file can_socket.cpp
 * @brief Can socket operations.
 */
#include "can_socket.h"
#include "can/CanPid68Writer.h"
#include "can/CanRepositoryWriter.h"
#include "can/ControllerReadbackError.h"
#include "can/Pid68ProgramResult.h"
#include "can_writer.h"
#include "internal/can_socket/functions.h"
#include "repository_read_policy.h"
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iomanip>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <poll.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

/** @brief Project interfaces for rnet. */
namespace rnet {
/** @brief Implementation details for rnet::detail_can_socket. */

using namespace detail_can_socket;

// namespace
std::unique_ptr<CanTransport> open_can_pid68_transport(const std::string &interface,
                                                       const std::filesystem::path &log,
                                                       const RepositoryFile &before,
                                                       const RepositoryFile &after) {
    validate_pid68_change(before, after);
    auto transport = std::make_unique<SocketCanReadTransport>(interface, log);
    transport->permitPid68(before, after);
    return transport;
}

std::unique_ptr<CanTransport> open_can_write_transport(const std::string &interface,
                                                       const std::filesystem::path &log,
                                                       const RepositoryFile &before,
                                                       const RepositoryFile &after, unsigned node) {
    if (!supported_write_node(node))
        throw std::runtime_error("Unsupported repository write node");
    validate_repository_change(before, after);
    auto transport = std::make_unique<SocketCanReadTransport>(interface, log);
    transport->permitPid68(before, after, node);
    return transport;
}

std::unique_ptr<CanTransport> open_can_read_transport(const std::string &interface,
                                                      const std::filesystem::path &log) {
    return std::make_unique<SocketCanReadTransport>(interface, log);
}
} // namespace rnet
