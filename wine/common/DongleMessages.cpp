/**
 * @file DongleMessages.cpp
 * @brief Dongle messages operations.
 */
#include "CCANMsg.h"
#include "CCANMsgResetTimer.h"
#include "CPOPMsg.h"
#include "CRawMsg.h"
#include "CUSBMsg.h"
#include "internal/DongleMessages/functions.h"

/** @brief Project interfaces for dongle_recovered. */
namespace dongle_recovered {

/**
 * @brief Ccanmsg::client shared by this implementation.
 * @note Process-level state is required by the existing platform callback/C ABI; its lifetime is
 * the process lifetime.
 */
std::uint8_t CCANMsg::client_ = 0;
/**
 * @brief Ccanmsg::server shared by this implementation.
 * @note Process-level state is required by the existing platform callback/C ABI; its lifetime is
 * the process lifetime.
 */
std::uint8_t CCANMsg::server_ = 0;

void EncodeLedTimeout(std::array<std::uint8_t, CUSBMsg::DATA_LENGTH> &data, std::size_t base,
                      std::uint16_t value) {
    if (value == 0) {
        data[base] = 0;
        data[base + 1] = 0;
        data[base + 2] = 0;
    } else if (value == 0xffff) {
        data[base] = 0;
        data[base + 1] = 0;
        data[base + 2] = 1;
    } else {
        data[base] = static_cast<std::uint8_t>(value >> 8);
        data[base + 1] = static_cast<std::uint8_t>(value);
        data[base + 2] = 0;
    }
}

} // namespace dongle_recovered
