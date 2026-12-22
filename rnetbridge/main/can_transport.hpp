#pragma once
#include "../core/can_transport.hpp"
#include <memory>
namespace rnetbridge {
std::unique_ptr<CanTransport> make_can_transport();
}
