/**
 * @file StreamState.cpp
 * @brief Raii guard restoring stream formatting after diagnostic output.
 */
#include "StreamState.h"
#include "CCANMsg.h"
#include "CCANMsgResetTimer.h"
#include "CPOPMsg.h"
#include "CRawMsg.h"
#include "CUSBMsg.h"
#include "RNetStream.h"

namespace dongle_recovered::rnet_stream_detail {
StreamState::StreamState(std::ostream &os)
    : os_(os), flags_(os.flags()), fill_(os.fill()), precision_(os.precision()) {}

StreamState::~StreamState() {
    os_.flags(flags_);
    os_.fill(fill_);
    os_.precision(precision_);
}
} // namespace dongle_recovered::rnet_stream_detail
