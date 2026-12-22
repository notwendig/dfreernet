/**
 * @file Result.h
 * @brief Captured process exit code and its standard output/error in a test.
 */
#pragma once
#include "types.h"
#include <string>

namespace detail_config_probe_test {
/**
 * @brief Captured process exit code and its standard output/error in a test.
 */
struct Result { /**
                 * @brief Code retained by this instance.
                 */
    int code;   /**
                 * @brief Out retained by this instance.
                 */
    std::string out, error /**< @brief Error value or retained state. */;
};
} // namespace detail_config_probe_test
