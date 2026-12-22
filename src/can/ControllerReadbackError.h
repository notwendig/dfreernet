/**
 * @file ControllerReadbackError.h
 * @brief Write verification failure retaining the controller readback document.
 */
#pragma once
#include "../can_reader.h"
#include "../repository_target.h"
#include <stdexcept>
#include <string>

namespace rnet {
/**
 * @brief Write verification failure retaining the controller readback document.
 */
class ControllerReadbackError : public std::runtime_error {
  public:
    /**
     * @brief Commit acknowledged retained by this instance.
     */
    bool commit_acknowledged;
    /**
     * @brief Constructs write verification failure retaining the controller readback document.
     * @param message User-facing error text or fragment message identifier.
     * @param acknowledged Acknowledged supplied by the caller.
     */
    ControllerReadbackError(const std::string &message, bool acknowledged);
};
} // namespace rnet
