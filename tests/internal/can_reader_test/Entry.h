/**
 * @file Entry.h
 * @brief Expected can direction and frame in a recorded transport fixture.
 */
#pragma once
#include "types.h"

/**
 * @brief Expected CAN direction and frame in a recorded transport fixture.
 */
struct Entry { /**
                * @brief Tx retained by this instance.
                */
    bool tx;   /**
                * @brief Frame retained by this instance.
                */
    CanFrame frame;
};
