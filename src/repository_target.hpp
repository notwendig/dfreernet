#pragma once
#include "can_reader.hpp"
namespace rnet {
// The two repository slots observed on the local system. Never infer a target
// from a filename, a failed request or the first available repository alone.
inline bool supported_write_node(unsigned node) { return node == 2 || node == 3; }
struct RepositoryTarget {
    unsigned node;
    std::vector<RepositoryFile> fresh;
};
RepositoryTarget find_repository_target(CanTransport &, const std::atomic<bool> &,
    const std::vector<RepositoryFile> &expected,
    const std::function<void(const std::string &)> &log = {});
}
