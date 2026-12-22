/**
 * @file Frame.h
 * @brief Recorded packet identifier, can identifier and payload in a capture fixture.
 */
#pragma once
#include "types.h"
#include <cstdint>

/**
 * @brief Recorded packet identifier, CAN identifier and payload in a capture fixture.
 */
struct Frame { /**
                * @brief Packet retained by this instance.
                */
    std::uint32_t packet = 0, id /**< @brief Id value or retained state. */ =
                                  0; /**
                                      * @brief Data retained by this instance.
                                      */
    rnet::Bytes data;
};
