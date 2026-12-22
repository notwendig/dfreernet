/**
 * @file CanSendQueue.h
 * @brief Bounded, nonblocking queue for ordered can transmissions.
 */
#pragma once
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <future>
#include <linux/can.h>
#include <mutex>
#include <sys/types.h>
#include <thread>

namespace rnet::qt {
/**
 * @brief Bounded, nonblocking queue for ordered CAN transmissions.
 */
class CanSendQueue final {
  public:
    /**
     * @brief Captured process exit code and its standard output/error in a test.
     */
    struct Result {         /**
                             * @brief Bytes retained by this instance.
                             */
        ssize_t bytes = -1; /**
                             * @brief Error retained by this instance.
                             */
        int error = 0;
    };

    /**
     * @brief Constructs bounded, nonblocking queue for ordered can transmissions.
     */
    CanSendQueue();
    /**
     * @brief Releases the resources owned by this can send queue instance.
     */
    ~CanSendQueue();
    /**
     * @brief Constructs bounded, nonblocking queue for ordered can transmissions.
     * @param argument1 Argument1 supplied by the caller.
     */
    CanSendQueue(const CanSendQueue &argument1) = delete;
    /**
     * @brief Implements operator= for this value or view.
     * @param argument1 Argument1 supplied by the caller.
     * @return The operator= result.
     */
    CanSendQueue &operator=(const CanSendQueue &argument1) = delete;
    /**
     * @brief Performs attach for can send queue.
     * @param fd Fd supplied by the caller.
     */
    void attach(int fd);
    /**
     * @brief Performs detach for can send queue.
     */
    void detach();
    /**
     * @brief Returns the inspect value.
     * @param check Check supplied by the caller.
     * @return True when the requested condition holds or the operation succeeds; otherwise false.
     */
    bool inspect(const std::function<bool(int)> &check);
    /**
     * @brief Reads can send queue.
     * @param frame CAN identifier and payload to process.
     * @return The read result.
     */
    ssize_t read(can_frame &frame);
    /**
     * @brief Sends the validated frame through this transport.
     * @param frame CAN identifier and payload to process.
     * @return The send result.
     * @warning May transmit CAN requests; callers must enforce the configured operation policy.
     */
    Result send(const can_frame &frame);

  private:
    /**
     * @brief Local aggregate holding request.
     */
    struct Request {
        /**
         * @brief Frame retained by this instance.
         */
        can_frame frame{};
        /**
         * @brief Generation retained by this instance.
         */
        unsigned long long generation = 0;
        /**
         * @brief Completion retained by this instance.
         */
        std::promise<Result> completion;
    };

    /**
     * @brief Queue mutex retained by this instance.
     */
    std::mutex queueMutex_, ioMutex_ /**< @brief Io mutex value or retained state. */;
    /**
     * @brief Ready retained by this instance.
     */
    std::condition_variable ready_;
    /**
     * @brief Queue retained by this instance.
     */
    std::deque<Request> queue_;
    /**
     * @brief Fd retained by this instance.
     */
    int fd_ = -1;
    /**
     * @brief Generation retained by this instance.
     */
    std::atomic<unsigned long long> generation_{0};
    /**
     * @brief Stopping retained by this instance.
     */
    bool stopping_ = false;
    /**
     * @brief Writer retained by this instance.
     */
    std::thread writer_;
    /**
     * @brief Performs run for can send queue.
     */
    void run();
};
} // namespace rnet::qt
