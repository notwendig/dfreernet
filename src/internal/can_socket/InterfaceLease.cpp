/**
 * @file InterfaceLease.cpp
 * @brief Exclusive process-level lease for a socketcan interface.
 */
#include "InterfaceLease.h"
#include "functions.h"

namespace rnet::detail_can_socket {
InterfaceLease::InterfaceLease(const std::string &interface) {
    auto name = "/tmp/rnet-socketcan-" + std::to_string(::geteuid()) + "-" + interface + ".lock";
    fd_ = ::open(name.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
    if (fd_ < 0)
        throw std::runtime_error("Cannot open CAN client lock");
    struct stat info{};
    if (::fstat(fd_, &info) || info.st_uid != ::geteuid() || ::flock(fd_, LOCK_EX | LOCK_NB)) {
        ::close(fd_);
        fd_ = -1;
        throw std::runtime_error("Another R-net client owns the CAN interface; no requests sent");
    }
}

InterfaceLease::~InterfaceLease() {
    if (fd_ >= 0)
        ::close(fd_);
}
} // namespace rnet::detail_can_socket
