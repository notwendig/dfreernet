/**
 * @file RNetStream.h
 * @brief Rnet stream operations.
 */
#pragma once

namespace dongle_recovered::rnet_stream_detail {
class StreamState;
}

#include "CCANMsg.h"
#include "CCANMsgResetTimer.h"
#include "CPOPMsg.h"
#include "CRawMsg.h"
#include "CUSBMsg.h"
#include "StreamState.h"
#include <iomanip>
#include <ostream>

namespace dongle_recovered {
namespace rnet_stream_detail {

/**
 * @brief Performs hex byte for the current operation.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param v Value to encode or apply.
 */
void HexByte(std::ostream &os, std::uint8_t v);
/**
 * @brief Performs hex data for the current operation.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param m M supplied by the caller.
 */
void HexData(std::ostream &os, const CCANMsg &m);
/**
 * @brief Performs node for the current operation.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param n Number of bytes or elements.
 */
void Node(std::ostream &os, std::uint8_t n);
} // namespace rnet_stream_detail

/**
 * @brief Implements operator<< for this value or view.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param m M supplied by the caller.
 * @return The operator<< result.
 */
std::ostream &operator<<(std::ostream &os, const CRawMsg &m);
/**
 * @brief Implements operator<< for this value or view.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param m M supplied by the caller.
 * @return The operator<< result.
 */
std::ostream &operator<<(std::ostream &os, const CUSBMsg &m);
/**
 * @brief Implements operator<< for this value or view.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param m M supplied by the caller.
 * @return The operator<< result.
 */
std::ostream &operator<<(std::ostream &os, const CCANMsg &m);
/**
 * @brief Implements operator<< for this value or view.
 * @param os Borrowed output stream whose formatting is preserved.
 * @param m M supplied by the caller.
 * @return The operator<< result.
 */
std::ostream &operator<<(std::ostream &os, const CPOPMsg &m);
} // namespace dongle_recovered
