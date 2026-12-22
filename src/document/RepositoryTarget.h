/**
 * @file RepositoryTarget.h
 * @brief Validated controller target and repository identity for an operation.
 */
#pragma once
#include "../can_reader.h"
#include <vector>

namespace rnet {
/**
 * @brief Validated controller target and repository identity for an operation.
 */
struct RepositoryTarget {
    /**
     * @brief Node retained by this instance.
     */
    unsigned node;
    /**
     * @brief Fresh retained by this instance.
     */
    std::vector<RepositoryFile> fresh;
};
} // namespace rnet
