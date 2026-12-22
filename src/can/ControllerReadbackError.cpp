/**
 * @file ControllerReadbackError.cpp
 * @brief Write verification failure retaining the controller readback document.
 */
#include "ControllerReadbackError.h"
#include "../can_writer.h"
#include "../document/RepositoryTarget.h"
#include "CanFrame.h"
#include "CanRepositoryReader.h"
#include "CanResponseTimeout.h"
#include "CanTransport.h"
#include "PopRejected.h"
#include "RepositoryAcquireRejected.h"

namespace rnet {
ControllerReadbackError::ControllerReadbackError(const std::string &message, bool acknowledged)
    : std::runtime_error(message), commit_acknowledged(acknowledged) {}
} // namespace rnet
