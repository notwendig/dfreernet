/**
 * @file RepositoryTarget.cpp
 * @brief Validated controller target and repository identity for an operation.
 */
#include "RepositoryTarget.h"
#include "../can/CanFrame.h"
#include "../can/CanRepositoryReader.h"
#include "../can/CanResponseTimeout.h"
#include "../can/CanTransport.h"
#include "../can/PopRejected.h"
#include "../can/RepositoryAcquireRejected.h"
#include "../repository_target.h"
#include <optional>
#include <set>

namespace rnet {
RepositoryTarget find_repository_target(CanTransport &transport, const std::atomic<bool> &cancelled,
                                        const std::vector<RepositoryFile> &expected,
                                        const std::function<void(const std::string &)> &log) {
    if (expected.empty())
        throw std::runtime_error("No files for repository target verification");
    std::set<std::uint32_t> selectors;
    for (const auto &file : expected)
        if (!selectors.insert(file.id).second)
            throw std::runtime_error("Duplicate repository target selector");
    std::optional<RepositoryTarget> match;
    for (unsigned node : {2u, 3u}) {
        if (cancelled)
            throw std::runtime_error("Repository target verification cancelled");
        CanRepositoryReader reader(transport, cancelled, node);
        try {
            if (reader.repository_status() != 0)
                throw std::runtime_error("Repository already owned; target verification refused");
        } catch (const PopRejected &error) {
            if (error.odi != 0x80 || error.code != 0x20)
                throw;
            if (log)
                log("TARGET_UNAVAILABLE node=" + std::to_string(node));
            continue;
        } catch (const CanResponseTimeout &) {
            if (cancelled)
                throw;
            if (log)
                log("TARGET_NO_RESPONSE node=" + std::to_string(node));
            continue;
        }
        RepositoryTarget candidate{node, {}};
        bool matches = true;
        for (const auto &file : expected) {
            RepositoryFile current;
            try {
                current = reader.read(file.id);
            } catch (const PopRejected &error) {
                if (error.odi != 0x81 || error.code != 0x25)
                    throw;
                matches = false;
                break;
            }
            if (current.id != file.id || current.version != file.version ||
                current.data != file.data) {
                matches = false;
                break;
            }
            candidate.fresh.push_back(std::move(current));
        }
        if (reader.repository_status() != 0)
            throw std::runtime_error("Target verification did not release repository access");
        if (!matches) {
            if (log)
                log("TARGET_MISMATCH node=" + std::to_string(node));
            continue;
        }
        if (match)
            throw std::runtime_error("Ambiguous repository target; no write attempted");
        match = std::move(candidate);
    }
    if (!match)
        throw std::runtime_error("No supported repository matches the complete affected baseline; "
                                 "read controller before writing");
    if (log)
        log("TARGET_VERIFIED node=" + std::to_string(match->node) +
            " files=" + std::to_string(match->fresh.size()));
    return std::move(*match);
}
} // namespace rnet
