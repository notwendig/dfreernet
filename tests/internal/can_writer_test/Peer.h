/**
 * @file Peer.h
 * @brief In-memory controller peer used to verify write protocol behavior.
 */
#pragma once
#include "../../../src/pe_image.h"
#include "types.h"
#include <atomic>
#include <deque>
#include <vector>

namespace detail_can_writer_test {
/**
 * @brief In-memory controller peer used to verify write protocol behavior.
 */
struct Peer : CanTransport {
    /** @brief Supported states or choices for mode. */
    enum Mode {
        /** @brief Normal state or value. */ Normal,
        /** @brief Busy state or value. */ Busy,
        /** @brief Reject buffer state or value. */ RejectBuffer,
        /** @brief Bad ready state or value. */ BadReady,
        /** @brief Cancel midway state or value. */ CancelMidway,
        /** @brief Bad staged crc state or value. */ BadStagedCrc,
        /** @brief Lost commit ack state or value. */ LostCommitAck,
        /** @brief Busy after commit state or value. */ BusyAfterCommit,
        /** @brief Busy18 after commit state or value. */ Busy18AfterCommit,
        /** @brief Bad readback state or value. */ BadReadback,
        /** @brief Nonzero attributes state or value. */ NonzeroAttributes
    };

    /**
     * @brief Mode retained by this instance.
     */
    Mode mode;
    /**
     * @brief File retained by this instance.
     */
    RepositoryFile file, before /**< @brief Before value or retained state. */,
        desired /**< @brief Desired value or retained state. */;
    /** @brief Borrowed state; the referenced object must outlive this instance. */
    std::atomic<bool> &cancel;
    /**
     * @brief Queue retained by this instance.
     */
    std::deque<CanFrame> queue;
    /**
     * @brief Owner retained by this instance.
     */
    unsigned owner = 0, readOffset /**< @brief Read offset value or retained state. */ = 0,
             readSeq /**< @brief Read seq value or retained state. */ = 1,
             writeSeq /**< @brief Write seq value or retained state. */ = 1,
             commits /**< @brief Commits value or retained state. */ = 0,
             allocations /**< @brief Allocations value or retained state. */ = 0,
             settlePolls /**< @brief Settle polls value or retained state. */ = 0;
    /**
     * @brief Writing retained by this instance.
     */
    bool writing = false, allocated /**< @brief Allocated value or retained state. */ = false,
         versionSet /**< @brief Version set value or retained state. */ = false,
         typeSet /**< @brief Type set value or retained state. */ = false,
         attributesSet /**< @brief Attributes set value or retained state. */ = false;
    /**
     * @brief Staged retained by this instance.
     */
    Bytes staged;
    /**
     * @brief Node retained by this instance.
     */
    unsigned node = 2;
    /**
     * @brief Tx retained by this instance.
     */
    std::vector<CanFrame> tx;
    /**
     * @brief Constructs in-memory controller peer used to verify write protocol behavior.
     * @param a A supplied by the caller.
     * @param b Repository entry or document to compare.
     * @param c C supplied by the caller.
     * @param m M supplied by the caller.
     */
    Peer(const RepositoryFile &a, const RepositoryFile &b, std::atomic<bool> &c, Mode m);
    /**
     * @brief Performs reply for peer.
     * @param tc Tc supplied by the caller.
     * @param odi POP object dictionary index.
     * @param value Value to read, display or apply.
     */
    void reply(unsigned tc, unsigned odi, unsigned value = 0);
    /**
     * @brief Reads window.
     */
    void readWindow();
    /**
     * @brief Sends the validated frame through this transport.
     * @param f F supplied by the caller.
     * @throws std::runtime_error If input validation or the underlying operation fails.
     */
    void send(const CanFrame &f) override;
    /**
     * @brief Processes incoming data and advances the bounded protocol state.
     * @param f F supplied by the caller.
     * @param argument2 Argument2 supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool receive(CanFrame &f, unsigned argument2) override;
};
} // namespace detail_can_writer_test
