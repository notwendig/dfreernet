/**
 * @file RecordedTransport.cpp
 * @brief Deterministic can fixture consuming an expected request/response script.
 */
#include "RecordedTransport.h"
#include "functions.h"

void RecordedTransport::send(const CanFrame &frame) {
    if (position == entries.size() || !entries[position].tx ||
        entries[position].frame.id != frame.id || entries[position].frame.data != frame.data)
        throw std::runtime_error(
            "Client request differs from independently recorded original CAN request at " +
            std::to_string(position));
    ++position;
}

bool RecordedTransport::receive(CanFrame &frame, unsigned) {
    if (position == entries.size() || entries[position].tx)
        throw std::runtime_error("Client waited instead of sending recorded request");
    frame = entries[position++].frame;
    if (cancel_after_acquire && position == 2)
        *cancel_after_acquire = true;
    return true;
}
