/**
 * @file CapturedBlockAssembler.h
 * @brief Assembler for repository blocks observed in a passive can capture.
 */
#pragma once
#include "../pe_image.h"
#include <cstddef>
#include <cstdint>
#include <optional>

namespace rnet {
/**
 * @brief Assembler for repository blocks observed in a passive CAN capture.
 */
class CapturedBlockAssembler {
    /**
     * @brief Payload retained by this instance.
     */
    Bytes payload_;
    /**
     * @brief Limit retained by this instance.
     */
    std::size_t limit_;
    /**
     * @brief Expected retained by this instance.
     */
    std::uint32_t expected_ = 1;
    /**
     * @brief Active retained by this instance.
     */
    bool active_ = false;
    /**
     * @brief Rejects captured block assembler.
     * @param message User-facing error text or fragment message identifier.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    [[noreturn]] void reject(const char *message);

  public:
    /**
     * @brief Constructs assembler for repository blocks observed in a passive can capture.
     * @param limit Limit supplied by the caller.
     */
    explicit CapturedBlockAssembler(std::size_t limit = 1024 * 1024);
    /**
     * @brief Returns the push value.
     * @param can_id Can id supplied by the caller.
     * @param data Input bytes or value data for the operation.
     * @return The push result.
     */
    std::optional<Bytes> push(std::uint32_t can_id, const Bytes &data);
    /**
     * @brief Returns finish for this captured block assembler.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void finish() const;
};
} // namespace rnet
