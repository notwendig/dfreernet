/**
 * @file Pid68ProgramResult.h
 * @brief Outcome and verified readback of a guarded pid68 programming operation.
 */
#pragma once
#include "../can_reader.h"
#include "../repository_target.h"

namespace rnet {
/**
 * @brief Outcome and verified readback of a guarded PID68 programming operation.
 */
struct Pid68ProgramResult {
    /**
     * @brief Readback retained by this instance.
     */
    RepositoryFile readback;
    /**
     * @brief Changed retained by this instance.
     */
    bool changed = false,
         commit_acknowledged /**< @brief Commit acknowledged value or retained state. */ = false,
         readback_verified /**< @brief Readback verified value or retained state. */ = false;
};
} // namespace rnet
