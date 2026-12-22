/**
 * @file functions.h
 * @brief Functions operations.
 */
#pragma once
#include "BlockReadState.h"
#include "BlockWriteState.h"
#include "Device.h"
#include "PeriodicSource.h"
#include "PostWriteState.h"
#include "ReplayRx.h"
#include "ReplayStep.h"
#include "ScheduledFrame.h"
#include "StoredBlock.h"
#include "WinSockApi.h"
#include "types.h"

namespace detail_ftd2xx {
/**
 * @brief Returns the module dir value.
 * @return The module dir result.
 */
std::string module_dir();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the join path value.
 * @param a A supplied by the caller.
 * @param b Input byte buffer or primitive value.
 * @return The join path result.
 */
std::string join_path(const std::string &a, const std::string &b);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the now us value.
 * @return The now us result.
 */
std::uint64_t now_us();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs logf for the current operation.
 * @param fmt Fmt supplied by the caller.
 */
void logf(const char *fmt, ...);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs rnet log object for the current operation.
 * @param direction Direction supplied by the caller.
 * @param pdu Pdu supplied by the caller.
 */
void rnet_log_object(const char *direction, const unsigned char *pdu);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Parses hex24.
 * @param src Src supplied by the caller.
 * @param out Out supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool parse_hex24(const std::string &src, std::array<unsigned char, kFrameSize> &out);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the hex24 value.
 * @param p P supplied by the caller.
 * @return The hex24 result.
 */
std::string hex24(const unsigned char *p);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the crc16 ccitt false update value.
 * @param crc Crc supplied by the caller.
 * @param data Input bytes or value data for the operation.
 * @param size Size of the input or requested range.
 * @return The crc16 ccitt false update result.
 */
std::uint16_t crc16_ccitt_false_update(std::uint16_t crc, const unsigned char *data,
                                       std::size_t size);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the crc16 ccitt false value.
 * @param data Input bytes or value data for the operation.
 * @param size Size of the input or requested range.
 * @return The crc16 ccitt false result.
 */
std::uint16_t crc16_ccitt_false(const unsigned char *data, std::size_t size);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the pop file checksum value.
 * @param selector Repository selector to request.
 * @param value89 Value89 supplied by the caller.
 * @param data Input bytes or value data for the operation.
 * @return The pop file checksum result.
 */
std::uint16_t pop_file_checksum(const std::array<unsigned char, 4> &selector, std::uint32_t value89,
                                const std::vector<unsigned char> &data);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the same selector value.
 * @param a A supplied by the caller.
 * @param b Input byte buffer or primitive value.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool same_selector(const std::array<unsigned char, 4> &a, const std::array<unsigned char, 4> &b);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the selector text value.
 * @param s S supplied by the caller.
 * @return The selector text result.
 */
std::string selector_text(const std::array<unsigned char, 4> &s);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs write u32 le for the current operation.
 * @param out Out supplied by the caller.
 * @param v Value to encode or apply.
 */
void write_u32_le(std::ostream &out, std::uint32_t v);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Reads u32 le.
 * @param in In supplied by the caller.
 * @param v Value to encode or apply.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool read_u32_le(std::istream &in, std::uint32_t &v);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Saves stored blocks locked.
 */
void save_stored_blocks_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Loads stored blocks.
 */
[[maybe_unused]] void load_stored_blocks();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Finds stored block locked.
 * @param selector Repository selector to request.
 * @param size Size of the input or requested range.
 * @return The find stored block locked result.
 */
StoredBlock *find_stored_block_locked(const std::array<unsigned char, 4> &selector,
                                      std::uint32_t size);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Finds stored block by selector locked.
 * @param selector Repository selector to request.
 * @return The find stored block by selector locked result.
 */
StoredBlock *find_stored_block_by_selector_locked(const std::array<unsigned char, 4> &selector);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the commit post write repository block locked value.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool commit_post_write_repository_block_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Stores block locked.
 * @param selector Repository selector to request.
 * @param data Input bytes or value data for the operation.
 */
void store_block_locked(const std::array<unsigned char, 4> &selector,
                        const std::vector<unsigned char> &data);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Loads replay.
 * @param path Input or destination filesystem path.
 */
[[maybe_unused]] void load_replay(const std::string &path);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs configure device for the current operation.
 * @param value Value to read, display or apply.
 */
void configure_device(const char *value);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the trace save fault value.
 * @param exception Exception supplied by the caller.
 * @return The trace save fault result.
 */
LONG CALLBACK trace_save_fault(EXCEPTION_POINTERS *exception);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the init once value.
 * @param argument1 Argument1 supplied by the caller.
 * @param argument2 Argument2 supplied by the caller.
 * @param argument3 Argument3 supplied by the caller.
 * @return The init once result.
 */
BOOL CALLBACK init_once(PINIT_ONCE argument1, PVOID argument2, PVOID *argument3);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs ensure init for the current operation.
 */
void ensure_init();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the valid handle value.
 * @param h H supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool valid_handle(FT_HANDLE h);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs signal event locked for the current operation.
 * @param events Events supplied by the caller.
 */
void signal_event_locked(DWORD events);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs signal pending events locked for the current operation.
 */
void signal_pending_events_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue bytes locked for the current operation.
 * @param p P supplied by the caller.
 * @param n Number of bytes or elements.
 */
void enqueue_bytes_locked(const unsigned char *p, size_t n);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Creates rx frame.
 * @param pdu Pdu supplied by the caller.
 * @return The make rx frame result.
 */
std::array<unsigned char, kFrameSize> make_rx_frame(const std::array<unsigned char, 19> &pdu);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the valid tx frame value.
 * @param f F supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool valid_tx_frame(const unsigned char *f);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue pdu locked for the current operation.
 * @param pdu Pdu supplied by the caller.
 */
void enqueue_pdu_locked(const std::array<unsigned char, 19> &pdu);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the rnet can live v16 locked value.
 * @param now Monotonic current time in milliseconds.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool rnet_can_live_v16_locked(std::uint64_t now);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Marks can rx v16 locked.
 * @param now Monotonic current time in milliseconds.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool mark_can_rx_v16_locked(std::uint64_t now);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs queue attached status locked for the current operation.
 */
void queue_attached_status_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs queue can filter status v16 locked for the current operation.
 */
void queue_can_filter_status_v16_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Stops can filter status v16 locked.
 */
void stop_can_filter_status_v16_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Decodes can id.
 * @param frame CAN identifier and payload to process.
 * @param canId Can id supplied by the caller.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool decode_can_id(const std::array<unsigned char, kFrameSize> &frame, std::uint32_t &canId);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the swap16 value.
 * @param v Value to encode or apply.
 * @return The swap16 result.
 */
unsigned short swap16(unsigned short v);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the proxy get u32le value.
 * @param p P supplied by the caller.
 * @return The proxy get u32le result.
 */
std::uint32_t proxy_get_u32le(const unsigned char *p);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs proxy put u32le for the current operation.
 * @param p P supplied by the caller.
 * @param v Value to encode or apply.
 */
void proxy_put_u32le(unsigned char *p, std::uint32_t v);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Creates proxy packet.
 * @param type Type supplied by the caller.
 * @param canId Can id supplied by the caller.
 * @param dlc Dlc supplied by the caller.
 * @param data Input bytes or value data for the operation.
 * @param flags Protocol or display flags.
 * @return The make proxy packet result.
 */
std::array<unsigned char, kCanProxyPacketSize>
make_proxy_packet(unsigned char type, std::uint32_t canId, unsigned char dlc,
                  const unsigned char *data, unsigned char flags = 0);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the valid proxy packet value.
 * @param p P supplied by the caller.
 * @param n Number of bytes or elements.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool valid_proxy_packet(const unsigned char *p, int n);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Encodes can id.
 * @param canId Can id supplied by the caller.
 * @param out Out supplied by the caller.
 * @param extended Extended supplied by the caller.
 */
void encode_can_id(std::uint32_t canId, unsigned char *out, bool extended);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Creates can rx frame.
 * @param canId Can id supplied by the caller.
 * @param data Input bytes or value data for the operation.
 * @param dlc Dlc supplied by the caller.
 * @param flags Protocol or display flags.
 * @return The make can rx frame result.
 */
std::array<unsigned char, kFrameSize> make_can_rx_frame(std::uint32_t canId,
                                                        const unsigned char *data,
                                                        unsigned char dlc, unsigned char flags = 0);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Loads winsock api.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool load_winsock_api();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Reports whether proxy send hello.
 */
void can_proxy_send_hello();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Reports whether proxy send frame locked.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool can_proxy_send_frame_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Reports whether proxy rx thread proc.
 * @param argument1 Argument1 supplied by the caller.
 * @return The can proxy rx thread proc result.
 */
DWORD WINAPI can_proxy_rx_thread_proc(LPVOID argument1);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Starts can proxy.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool start_can_proxy();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the legacy periodic interval us value.
 * @param frame CAN identifier and payload to process.
 * @param decodedId Decoded id supplied by the caller.
 * @return The legacy periodic interval us result.
 */
std::uint64_t legacy_periodic_interval_us(const std::array<unsigned char, kFrameSize> &frame,
                                          std::uint32_t *decodedId = nullptr);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Reports whether status periodic.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool is_status_periodic(const std::array<unsigned char, kFrameSize> &frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs wake scheduler locked for the current operation.
 */
void wake_scheduler_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs schedule frame locked for the current operation.
 * @param frame CAN identifier and payload to process.
 * @param delayUs Delay us supplied by the caller.
 */
void schedule_frame_locked(const std::array<unsigned char, kFrameSize> &frame,
                           std::uint64_t delayUs);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Updates periodic locked.
 * @param frame CAN identifier and payload to process.
 * @param canId Can id supplied by the caller.
 * @param intervalUs Interval us supplied by the caller.
 */
void update_periodic_locked(const std::array<unsigned char, kFrameSize> &frame, std::uint32_t canId,
                            std::uint64_t intervalUs);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Updates status periodic locked.
 * @param frame CAN identifier and payload to process.
 */
void update_status_periodic_locked(const std::array<unsigned char, kFrameSize> &frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Publishes periodic locked.
 * @param source Source supplied by the caller.
 * @param now Monotonic current time in milliseconds.
 * @param tag Tag supplied by the caller.
 */
void emit_periodic_locked(PeriodicSource &source, std::uint64_t now, const char *tag);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Advances due locked.
 * @return The next due locked result.
 */
std::uint64_t next_due_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the scheduler thread proc value.
 * @param argument1 Argument1 supplied by the caller.
 * @return The scheduler thread proc result.
 */
DWORD WINAPI scheduler_thread_proc(LPVOID argument1);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Starts scheduler.
 */
void start_scheduler();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs remember pop reply header locked for the current operation.
 * @param frame CAN identifier and payload to process.
 */
void remember_pop_reply_header_locked(const std::array<unsigned char, kFrameSize> &frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue pop response locked for the current operation.
 * @param payload Payload supplied by the caller.
 */
void enqueue_pop_response_locked(const std::array<unsigned char, 8> &payload);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue pop ack locked for the current operation.
 * @param odi POP object dictionary index.
 */
void enqueue_pop_ack_locked(unsigned char odi);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue pop u32 locked for the current operation.
 * @param odi POP object dictionary index.
 * @param value Value to read, display or apply.
 */
void enqueue_pop_u32_locked(unsigned char odi, std::uint32_t value);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue block open ack locked for the current operation.
 * @param size Size of the input or requested range.
 * @param window Window supplied by the caller.
 */
void enqueue_block_open_ack_locked(std::uint32_t size, unsigned window = 0);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue block download ready locked for the current operation.
 * @param size Size of the input or requested range.
 * @param blockSize Block size supplied by the caller.
 */
void enqueue_block_download_ready_locked(std::uint32_t size, unsigned blockSize);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue block download segment response locked for the current operation.
 */
void enqueue_block_download_segment_response_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue pop end locked for the current operation.
 * @param odi POP object dictionary index.
 */
void enqueue_pop_end_locked(unsigned char odi);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue block crc locked for the current operation.
 * @param crc Crc supplied by the caller.
 */
void enqueue_block_crc_locked(std::uint16_t crc);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs enqueue block segment locked for the current operation.
 * @param segment Segment supplied by the caller.
 * @param data Input bytes or value data for the operation.
 * @param dlc Dlc supplied by the caller.
 * @param last Last supplied by the caller.
 */
void enqueue_block_segment_locked(std::uint32_t segment, const unsigned char *data, unsigned dlc,
                                  bool last);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Publishes block read window locked.
 */
void emit_block_read_window_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the handle stored block metadata read locked value.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
[[maybe_unused]] bool handle_stored_block_metadata_read_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Starts stored block read locked.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
[[maybe_unused]] bool start_stored_block_read_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the handle block read ack locked value.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
[[maybe_unused]] bool handle_block_read_ack_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs observe pop control locked for the current operation.
 * @param frame CAN identifier and payload to process.
 */
[[maybe_unused]] void observe_pop_control_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the handle dynamic pop control locked value.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
[[maybe_unused]] bool handle_dynamic_pop_control_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the capture block write segment locked value.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
[[maybe_unused]] bool capture_block_write_segment_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the replay locked value.
 * @param frame CAN identifier and payload to process.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
[[maybe_unused]] bool replay_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs process usb command locked for the current operation.
 * @param usb Usb supplied by the caller.
 */
void process_usb_command_locked(const CUSBMsg &usb);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Returns the v11 frame equal value.
 * @param a A supplied by the caller.
 * @param b Input byte buffer or primitive value.
 * @return True when the requested condition holds or the operation succeeds; otherwise false.
 */
bool v11_frame_equal(const unsigned char *a, const unsigned char *b);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs v11 track tx meta locked for the current operation.
 * @param frame CAN identifier and payload to process.
 */
void v11_track_tx_meta_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs v11 rewrite rx meta locked for the current operation.
 * @param data Input bytes or value data for the operation.
 * @param n Number of bytes or elements.
 */
void v11_rewrite_rx_meta_locked(unsigned char *data, DWORD n);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs process frame locked for the current operation.
 * @param frame CAN identifier and payload to process.
 */
void process_frame_locked(const unsigned char *frame);
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Performs consume tx locked for the current operation.
 */
void consume_tx_locked();
} // namespace detail_ftd2xx

namespace detail_ftd2xx {
/**
 * @brief Resets io locked.
 * @param argument1 Argument1 supplied by the caller.
 */
void reset_io_locked(bool argument1 /*resetReplay*/);
} // namespace detail_ftd2xx

/**
 * @brief Returns the dll main value.
 * @param h H supplied by the caller.
 * @param reason Reason for the state transition.
 * @param argument3 Argument3 supplied by the caller.
 * @return The dll main result.
 */
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID argument3);
