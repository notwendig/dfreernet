#pragma once
#include "can_transport.hpp"
#include <array>
#include <set>
#include <vector>

namespace rnetbridge {
using Identity = std::array<uint8_t, 8>;
using Word = std::array<uint8_t, 4>;
struct TableRecord {
  CanFrame frame;
  int64_t offset;
};
struct EnrollmentProfile {
  Identity identity, keys;
  std::array<Identity, 5> identities;
  std::set<uint16_t> arbitration_words;
  std::vector<TableRecord> records;
  bool resume = false, verify_jsm = false;
  std::array<Word, 2> configuration{};
  Word flags{}, profiles{};
};
class Registration {
public:
  Registration(const EnrollmentProfile &profile, CanTransport &transport);
  void receive(const CanFrame &frame, int64_t now);
  void tick(int64_t now);
  void reset();
  bool ready() const { return phase_ == Phase::Ready; }
  bool restartBarrier() const { return restart_latched_; }
  void requireRestart() {
    restart_latched_ = true;
    reset();
  }
  bool restartRequired() const { return phase_ == Phase::RestartRequired; }
  const char *status() const;
  const char *error() const { return error_; }

private:
  enum class Phase {
    Idle,
    Discovery,
    Tables,
    Config,
    Flags,
    Mode,
    Peers,
    ResumeFingerprint,
    ResumeIdentities,
    ResumeConfig,
    ResumeFlags,
    ResumeProfiles,
    ResumeJsm,
    ResumeLocation,
    ResumeData,
    RestartRequired,
    Ready,
    Failed
  };
  struct Stage {
    std::vector<TableRecord> own, peers;
    std::vector<bool> seen;
    int64_t duration = 0;
  };
  const EnrollmentProfile &profile_;
  CanTransport &transport_;
  Phase phase_ = Phase::Idle;
  const char *error_ = "";
  int64_t deadline_ = 0, started_ = 0, next_ = 0, stage_started_ = 0,
          fingerprint_at_ = -1;
  bool initial_configuration_active_ = false,
       initial_configuration_done_ = false, tables_complete_ = false;
  bool restart_latched_ = false;
  bool normal_confirmed_ = false;
  bool link_seen_ = false, initial_ = false, advertising_ = false,
       enumerated_ = false, metadata_sent_ = false, discovery_ended_ = false;
  unsigned serial_parts_ = 0, initialized_ = 0, ready_peers_ = 0;
  int advertisements_ = 0, responses_ = 0, stage_ = 0, sent_ = 0, step_ = 0,
      identity_step_ = 0, eeprom_step_ = 0, driver_frames_ = 0, heartbeats_ = 0;
  std::array<std::vector<uint8_t>, 5> peers_{};
  std::set<unsigned> identities_seen_;
  std::set<uint16_t> words_;
  std::vector<Stage> stages_;
  std::array<Word, 7> values_{};
  std::vector<uint8_t> registration_;
  bool announced_ = false, page_open_ = false;
  void fail(const char *error);
  void send(const CanFrame &frame);
  void send_hex(uint32_t id, const char *hex);
  void begin(int64_t now);
  void begin_configuration(int64_t now, bool resume);
  void configuration(const CanFrame &frame, int64_t now);
  void resume(const CanFrame &frame, int64_t now);
  void identity_request();
  void location_request();
  void tables_tick(int64_t now);
};
} // namespace rnetbridge
