/**
 * @file Exchange.h
 * @brief Request, response and width of one startup configuration exchange.
 */
#pragma once
#include "types.h"

namespace attendant::detail_StartupConfig {
/**
 * @brief Request, response and width of one startup configuration exchange.
 */
struct Exchange {
    /**
     * @brief Request retained by this instance.
     */
    const char *request;
    /**
     * @brief Reply retained by this instance.
     */
    const char *reply;
    /**
     * @brief Variable retained by this instance.
     */
    bool variable;
};
} // namespace attendant::detail_StartupConfig
