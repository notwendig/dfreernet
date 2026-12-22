/**
 * @file types.h
 * @brief Types operations.
 */
#pragma once
#include "../../can/CanPid68Writer.h"
#include "../../can/CanRepositoryWriter.h"
#include "../../can/ControllerReadbackError.h"
#include "../../can/Pid68ProgramResult.h"
#include "../../can_socket.h"
#include "../../can_writer.h"
#include "../../repository_read_policy.h"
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

namespace rnet::detail_can_socket {
class InterfaceLease;

class SocketCanReadTransport;
} // namespace rnet::detail_can_socket

// namespace rnet

namespace rnet {
namespace detail_can_socket {}
using namespace detail_can_socket;

namespace detail_can_socket {}
using namespace detail_can_socket;
} // namespace rnet
