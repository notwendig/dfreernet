/**
 * @file StreamState.h
 * @brief Raii guard restoring stream formatting after diagnostic output.
 */
#pragma once
#include <iomanip>
#include <ostream>

/** @brief Project interfaces for dongle_recovered::rnet_stream_detail. */
namespace dongle_recovered::rnet_stream_detail {
/**
 * @brief RAII guard restoring stream formatting after diagnostic output.
 */
class StreamState {
  public:
    /**
     * @brief Constructs raii guard restoring stream formatting after diagnostic output.
     * @param os Borrowed output stream whose formatting is preserved.
     */
    explicit StreamState(std::ostream &os);
    /**
     * @brief Releases the resources owned by this stream state instance.
     */
    ~StreamState();

  private:
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    std::ostream &os_;
    /**
     * @brief Flags retained by this instance.
     */
    std::ios::fmtflags flags_;
    /**
     * @brief Fill retained by this instance.
     */
    char fill_;
    /**
     * @brief Precision retained by this instance.
     */
    std::streamsize precision_;
};
} // namespace dongle_recovered::rnet_stream_detail
