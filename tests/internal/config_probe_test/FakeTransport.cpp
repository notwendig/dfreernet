/**
 * @file FakeTransport.cpp
 * @brief In-memory can transport for configuration-reader tests.
 */
#include "FakeTransport.h"
#include "functions.h"

namespace detail_config_probe_test {
void FakeTransport::send(const rnet::CanFrame &frame) {
    requests.push_back(frame);
    pending = frame;
}

bool FakeTransport::receive(rnet::CanFrame &frame, unsigned) {
    if (scenario == Scenario::TransportError)
        throw std::runtime_error("fake interface lost");
    unsigned node = pending.data.at(0) & 15;
    unsigned tc = pending.data[0] & 0xf0, odi = pending.data[1];
    if (scenario == Scenario::Silent || node != 3)
        throw rnet::CanResponseTimeout();
    if (scenario == Scenario::TransferTimeout && tc == 0x20 && pending.data[4] == 0x1f)
        throw rnet::CanResponseTimeout();
    frame = {0x790 + node,
             {std::uint8_t(tc == 0x40 ? 0x2f : 0x4f), std::uint8_t(odi), 0, 0, 0, 0, 0, 0}};
    return true;
}
} // namespace detail_config_probe_test
