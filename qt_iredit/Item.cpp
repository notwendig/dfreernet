/**
 * @file Item.cpp
 * @brief Ir menu entry containing a label and its infrared command.
 */

#include "Item.h"

namespace iredit {
bool Item::folder() const {
    return flags & 0x40;
}

bool Item::macro() const {
    return flags & 0x10;
}
} // namespace iredit
