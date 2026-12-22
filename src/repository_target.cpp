/**
 * @file repository_target.cpp
 * @brief Repository target operations.
 */
#include "repository_target.h"

namespace rnet {
bool supported_write_node(unsigned node) {
    return node == 2 || node == 3;
}
} // namespace rnet
