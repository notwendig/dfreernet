/**
 * @file can_stdio.cpp
 * @brief Can stdio operations.
 */
#include "can_socket.h"
#include "internal/can_stdio/functions.h"
#include "repository_read_policy.h"
#include <cerrno>
#include <chrono>
#include <fcntl.h>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <poll.h>
#include <sstream>
#include <unistd.h>

namespace rnet {
/** @brief Implementation details for rnet::detail_can_stdio. */

using namespace detail_can_stdio;

std::unique_ptr<CanTransport> open_stdio_read_transport(const std::filesystem::path &log) {
    return std::make_unique<StdioReadTransport>(log);
}
} // namespace rnet
