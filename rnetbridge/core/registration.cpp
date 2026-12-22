#include "registration.hpp"
#include <algorithm>
#include <cstring>
#include <map>

namespace rnetbridge {
namespace {
CanFrame empty(uint32_t id) {
  CanFrame f;
  f.id = id;
  f.extended = id > 0x7ff;
  return f;
}
CanFrame payload(uint32_t id, const Identity &data) {
  auto f = empty(id);
  f.length = 8;
  f.data = data;
  return f;
}
const char *requests[] = {"2380000010000000", "4380000000000000",
                          "2381000006000100", "438f000000000000",
                          "2381000002000000", "438f000000000000",
                          "2380000000000000"};
const Identity replies[] = {{{0x40, 0x80}}, {{0x20, 0x80, 0, 0, 0x10}},
                            {{0x40, 0x81}}, {{0x20, 0x8f}},
                            {{0x40, 0x81}}, {{0x20, 0x8f}},
                            {{0x40, 0x80}}};
Word tail(const CanFrame &f) {
  Word result;
  std::copy_n(f.data.begin() + 4, 4, result.begin());
  return result;
}
uint8_t hex_digit(char c) {
  return c >= 'a' ? uint8_t(c - 'a' + 10) : uint8_t(c - '0');
}
} // namespace
Registration::Registration(const EnrollmentProfile &profile,
                           CanTransport &transport)
    : profile_(profile), transport_(transport) {
  std::map<unsigned, size_t> indices;
  std::map<unsigned, int64_t> origins;
  for (const auto &record : profile.records) {
    const auto group = record.frame.id & 0xffe0u;
    if (!indices.count(group)) {
      indices[group] = stages_.size();
      origins[group] = record.offset;
      stages_.push_back({});
    }
    auto adjusted = record;
    adjusted.offset -= origins[group];
    auto &stage = stages_[indices[group]];
    if (((record.frame.id >> 16) & 15) == 0)
      stage.own.push_back(adjusted);
    else
      stage.peers.push_back(adjusted);
    stage.duration = std::max(stage.duration, adjusted.offset);
  }
  reset();
}
void Registration::reset() {
  phase_ = restart_latched_ ? Phase::RestartRequired : Phase::Idle;
  initial_configuration_active_ = initial_configuration_done_ =
      tables_complete_ = false;
  error_ = "";
  normal_confirmed_ = false;
  initial_ = advertising_ = enumerated_ = metadata_sent_ = discovery_ended_ =
      false;
  serial_parts_ = initialized_ = ready_peers_ = 0;
  advertisements_ = responses_ = stage_ = sent_ = step_ = identity_step_ =
      eeprom_step_ = 0;
  driver_frames_ = heartbeats_ = 0;
  fingerprint_at_ = -1;
  announced_ = page_open_ = false;
  peers_ = {};
  identities_seen_.clear();
  words_.clear();
  registration_.clear();
  for (auto &stage : stages_)
    stage.seen.assign(stage.peers.size(), false);
}
const char *Registration::status() const {
  if (phase_ == Phase::Idle)
    return "Waiting for CAN startup or registered network";
  if (phase_ == Phase::Ready)
    return "BGM registration verified";
  if (phase_ == Phase::RestartRequired)
    return "Initial registration complete; restart R-net before control";
  if (phase_ == Phase::Failed)
    return error_;
  return "BGM registration in progress";
}
void Registration::fail(const char *error) {
  if (page_open_ && transport_.connected())
    send_hex(0x780, "2380000000000000");
  page_open_ = false;
  phase_ = Phase::Failed;
  error_ = error;
}
void Registration::send(const CanFrame &frame) {
  if (!transport_.send(frame)) {
    phase_ = Phase::Failed;
    error_ = "CAN transport transmit failed";
  }
}
void Registration::send_hex(uint32_t id, const char *hex) {
  auto frame = empty(id);
  frame.length = uint8_t(strlen(hex) / 2);
  for (unsigned i = 0; i < frame.length; ++i)
    frame.data[i] =
        uint8_t(hex_digit(hex[2 * i]) * 16 + hex_digit(hex[2 * i + 1]));
  send(frame);
}
void Registration::begin(int64_t now) {
  restart_latched_ = false;
  reset();
  phase_ = Phase::Discovery;
  advertising_ = true;
  next_ = now + 200;
  deadline_ = now + 6000;
  started_ = now;
}
void Registration::begin_configuration(int64_t now, bool resume_mode) {
  if (!resume_mode && (!normal_confirmed_ || initial_)) {
    fail("Configuration access requires a verified registered restart");
    return;
  }
  phase_ = resume_mode ? Phase::ResumeConfig : Phase::Config;
  step_ = 0;
  page_open_ = true;
  deadline_ = now + 1000;
  send_hex(0x780, requests[0]);
}
void Registration::configuration(const CanFrame &frame, int64_t now) {
  if (frame.id != 0x793 || frame.length != 8)
    return;
  const auto &expected = replies[step_];
  if ((frame.data[0] & 0xf0) == 0xc0 && (frame.data[0] & 15) == 0 &&
      std::equal(frame.data.begin() + 1, frame.data.begin() + 4,
                 expected.begin() + 1)) {
    fail("Configuration request rejected");
    return;
  }
  const size_t match = step_ == 3 || step_ == 5 ? 4 : 8;
  if (!std::equal(frame.data.begin(), frame.data.begin() + match,
                  expected.begin()))
    return;
  values_[step_] = tail(frame);
  if (++step_ < 7) {
    deadline_ = now + 1000;
    send_hex(0x780, requests[step_]);
    return;
  }
  page_open_ = false;
  if (phase_ == Phase::Tables && initial_configuration_active_) {
    initial_configuration_active_ = false;
    initial_configuration_done_ = true;
    if (tables_complete_)
      phase_ = Phase::RestartRequired;
    return;
  }
  if (phase_ == Phase::ResumeConfig) {
    if (!profile_.verify_jsm && (values_[3] != profile_.configuration[0] ||
                                 values_[5] != profile_.configuration[1])) {
      fail("Stored BGM configuration differs from profile");
      return;
    }
    phase_ = Phase::ResumeFlags;
  } else {
    phase_ = Phase::Flags;
  }
  deadline_ = now + 1000;
  send_hex(0x780, "4340000000000000");
}
void Registration::identity_request() {
  Identity request{};
  request[0] = uint8_t(0x40 | (1 + identity_step_ / 2));
  request[1] = uint8_t(0xc8 + identity_step_ % 2);
  send(payload(0x78f, request));
}
void Registration::location_request() {
  Identity request{{0x21, 0, 1, 0}};
  const uint32_t offset = 0x1a8 + unsigned(eeprom_step_) * 4;
  for (unsigned i = 0; i < 4; ++i)
    request[4 + i] = uint8_t(offset >> (8 * i));
  send(payload(0x78f, request));
}
void Registration::resume(const CanFrame &frame, int64_t now) {
  if (frame.id == 0x780 || frame.id == 0x02000000 || frame.id == 0x040 ||
      frame.id == 0x1fb00000 || (profile_.verify_jsm && frame.id == 0x78f)) {
    fail("Another device is using the BGM registration channel");
    return;
  }
  if (phase_ == Phase::ResumeFingerprint) {
    if (frame.id == 0x00e) {
      if (frame.length != 8 || frame.data != profile_.identities[1]) {
        fail("Registered device identity differs from profile");
        return;
      }
      ++driver_frames_;
    }
    if (frame.id == 0x03c30f0f && frame.length &&
        std::all_of(frame.data.begin(), frame.data.begin() + frame.length,
                    [](uint8_t b) { return b == 0x87; }))
      ++heartbeats_;
    if (frame.id == 0x00e || frame.id == 0x03c30f0f) {
      if (fingerprint_at_ < 0)
        fingerprint_at_ = now;
      if (now - fingerprint_at_ > 300) {
        driver_frames_ = heartbeats_ = 0;
        fingerprint_at_ = now;
      }
    }
    if (driver_frames_ >= 2 && heartbeats_ >= 2) {
      phase_ = Phase::ResumeIdentities;
      deadline_ = now + 500;
      identity_request();
    }
    return;
  }
  if (phase_ == Phase::ResumeIdentities) {
    const unsigned node = 1 + identity_step_ / 2,
                   odi = 0xc8 + identity_step_ % 2;
    if (frame.id != 0x790 + node || frame.length != 8 || frame.data[1] != odi ||
        frame.data[2] || frame.data[3])
      return;
    if (frame.data[0] == 0xcf) {
      fail("Registered identity read rejected");
      return;
    }
    if (frame.data[0] != 0x2f)
      return;
    if (!std::equal(frame.data.begin() + 4, frame.data.end(),
                    profile_.identities[node].begin() +
                        (identity_step_ % 2) * 4)) {
      fail("Registered device identity differs from profile");
      return;
    }
    if (++identity_step_ < 8) {
      deadline_ = now + 500;
      identity_request();
    } else
      begin_configuration(now, true);
    return;
  }
  if (phase_ == Phase::ResumeConfig) {
    configuration(frame, now);
    return;
  }
  if (phase_ == Phase::ResumeFlags || phase_ == Phase::ResumeProfiles) {
    const uint8_t odi = phase_ == Phase::ResumeFlags ? 0x40 : 0x50;
    if (frame.id != 0x793 || frame.length != 8 || frame.data[1] != odi ||
        frame.data[2] || frame.data[3])
      return;
    if (frame.data[0] == 0xc0) {
      fail("Registered configuration read rejected");
      return;
    }
    if (frame.data[0] != 0x20)
      return;
    if (tail(frame) !=
        (phase_ == Phase::ResumeFlags ? profile_.flags : profile_.profiles)) {
      fail("Stored BGM configuration differs from profile");
      return;
    }
    deadline_ = now + 500;
    if (phase_ == Phase::ResumeFlags) {
      phase_ = Phase::ResumeProfiles;
      send_hex(0x780, "4350000000000000");
    } else if (profile_.verify_jsm) {
      phase_ = Phase::ResumeJsm;
      send_hex(0x78f, "41c7000000000000");
    } else
      phase_ = Phase::Ready;
    return;
  }
  const unsigned odi = phase_ == Phase::ResumeJsm        ? 0xc7
                       : phase_ == Phase::ResumeLocation ? 0x100
                                                         : 0x104;
  if (frame.id != 0x791 || frame.length != 8 || frame.data[1] != (odi & 255) ||
      frame.data[2] != (odi >> 8) || frame.data[3])
    return;
  if (frame.data[0] == 0xcf) {
    fail("JSM registration read rejected");
    return;
  }
  if (frame.data[0] != (phase_ == Phase::ResumeLocation ? 0x4f : 0x2f))
    return;
  deadline_ = now + 500;
  if (phase_ == Phase::ResumeJsm) {
    if (tail(frame) != Word{{2, 0, 0, 0}}) {
      fail("JSM registration target differs from profile");
      return;
    }
    phase_ = Phase::ResumeLocation;
    location_request();
    return;
  }
  if (phase_ == Phase::ResumeLocation) {
    phase_ = Phase::ResumeData;
    send_hex(0x78f, "4104010000000000");
    return;
  }
  registration_.insert(registration_.end(), frame.data.begin() + 4,
                       frame.data.end());
  if (++eeprom_step_ < 7) {
    phase_ = Phase::ResumeLocation;
    location_request();
    return;
  }
  if (registration_.size() != 28 || registration_[2] != 1 ||
      registration_[3] != 5 || registration_[6] != 3 ||
      registration_[23] != 2 ||
      !std::equal(profile_.keys.begin(), profile_.keys.end(),
                  registration_.begin() + 14)) {
    fail("Stored JSM registration differs from profile");
    return;
  }
  phase_ = Phase::Ready;
}
void Registration::tables_tick(int64_t now) {
  if (initial_configuration_active_ && now >= deadline_) {
    fail("Initial configuration response timed out");
    return;
  }
  if (tables_complete_) {
    if (initial_configuration_done_)
      phase_ = Phase::RestartRequired;
    else if (!initial_configuration_active_)
      fail("Initial configuration trigger missing");
    return;
  }
  if (now < stage_started_)
    return;
  if (now >= started_ + 30000) {
    fail("Startup table transfer timed out");
    return;
  }
  auto &stage = stages_[stage_];
  if (now - stage_started_ > stage.duration + 1500) {
    fail("Startup table peer response timed out");
    return;
  }
  bool available = size_t(sent_) < stage.own.size() &&
                   now - stage_started_ >= stage.own[sent_].offset;
  if (size_t(sent_) < stage.own.size() &&
      stage.own[sent_].frame.id == 0x1ec03061) {
    available = false;
    for (size_t i = 0; i < stage.peers.size(); ++i) {
      const auto &peer = stage.peers[i].frame;
      if (peer.id == 0x1ec33060 && stage.seen[i] &&
          std::equal(peer.data.begin() + 1, peer.data.end(),
                     stage.own[sent_].frame.data.begin() + 1))
        available = true;
    }
  }
  if (available)
    send(stage.own[sent_++].frame);
  if (size_t(sent_) == stage.own.size() &&
      std::all_of(stage.seen.begin(), stage.seen.end(),
                  [](bool b) { return b; })) {
    if (++stage_ == int(stages_.size())) {
      tables_complete_ = true;
      if (initial_configuration_done_)
        phase_ = Phase::RestartRequired;
    } else {
      sent_ = 0;
      stage_started_ = now + 10;
    }
  }
}
void Registration::tick(int64_t now) {
  const bool link = transport_.connected();
  if (!link) {
    if (link_seen_)
      reset();
    link_seen_ = false;
    return;
  }
  link_seen_ = true;
  if (phase_ == Phase::Idle || phase_ == Phase::Ready ||
      phase_ == Phase::Failed || phase_ == Phase::RestartRequired)
    return;
  if (phase_ == Phase::Tables) {
    tables_tick(now);
    return;
  }
  if (now >= deadline_) {
    fail("BGM registration response timed out");
    return;
  }
  if (phase_ != Phase::Discovery || now < next_)
    return;
  if (normal_confirmed_) {
    begin_configuration(now, false);
    return;
  }
  if (!advertising_)
    return;
  if (!initial_) {
    advertising_ = false;
    peers_ = {};
    for (unsigned i = 0; i < 8; ++i)
      send(empty(0x1f000000u | (i << 20) | (uint32_t(profile_.keys[i]) << 8) |
                 profile_.identity[i]));
  } else {
    if (++advertisements_ > 20) {
      fail("No response to module announcement");
      return;
    }
    next_ = now + 50;
    send(empty(0x1f000000u | (uint32_t(profile_.keys[0]) << 8) |
               profile_.identity[0]));
  }
}
void Registration::receive(const CanFrame &frame, int64_t now) {
  if (!transport_.connected())
    return;
  if (frame.remote) {
    // The existing Linux enrollment receives RTR protocol frames as empty
    // payloads. Enumeration uses both data and remote requests on this bus.
    if (frame.id == 2 && !frame.extended) {
      reset();
      return;
    }
    if (phase_ == Phase::Discovery &&
        (frame.id == 0x7b0 || frame.id >= 0x1f000000u)) {
      CanFrame request = frame;
      request.remote = false;
      request.length = 0;
      request.data = {};
      receive(request, now);
    }
    return;
  }
  if (frame.id == 0 && frame.length == 0) {
    reset();
    return;
  }
  if (frame.id == 0x00c && frame.length == 0) {
    begin(now);
    return;
  }
  if (phase_ == Phase::Idle && profile_.resume &&
      (frame.id == 0x00e || frame.id == 0x03c30f0f)) {
    phase_ = Phase::ResumeFingerprint;
    started_ = now;
    deadline_ = now + 1500;
  }
  if (phase_ == Phase::Failed || phase_ == Phase::Idle ||
      phase_ == Phase::RestartRequired)
    return;
  if (frame.id == 0x1fb00000 && frame.length == 8 &&
      frame.data != profile_.identity) {
    fail("Slot 0 contains another device");
    return;
  }
  if (phase_ >= Phase::ResumeFingerprint && phase_ <= Phase::ResumeData) {
    if (now - started_ >= 15000 || now >= deadline_) {
      fail("Registered BGM verification timed out");
      return;
    }
    resume(frame, now);
    return;
  }
  if (phase_ == Phase::Ready) {
    if (frame.id == 0x02000000)
      fail("Another device sends joystick slot 0");
    return;
  }
  if (phase_ == Phase::Config) {
    configuration(frame, now);
    return;
  }
  if (phase_ == Phase::Flags || phase_ == Phase::Mode ||
      phase_ == Phase::Peers) {
    if (frame.id >= 0x041 && frame.id <= 0x044 && frame.length == 4) {
      const auto bit = 1u << (frame.id - 0x041);
      if (frame.data == Identity{})
        initialized_ |= bit;
      if (frame.data == Identity{{0x80}})
        ready_peers_ |= bit;
    }
    if (frame.id == 0x793 && frame.length == 8 && phase_ != Phase::Peers) {
      const uint8_t odi = phase_ == Phase::Flags ? 0x40 : 0x50;
      if (frame.data[1] == odi && !frame.data[2] && !frame.data[3]) {
        if (frame.data[0] == 0xc0) {
          fail("Readiness request rejected");
          return;
        }
        if (frame.data[0] == 0x20) {
          if (phase_ == Phase::Flags) {
            phase_ = Phase::Mode;
            deadline_ = now + 1000;
            send_hex(0x780, "4350000000000000");
          } else {
            phase_ = Phase::Peers;
            deadline_ = now + 3000;
            send_hex(0x040, "00000000");
          }
        }
      }
    }
    if (phase_ == Phase::Peers && initialized_ == 15 && !announced_) {
      announced_ = true;
      send_hex(0x040, "80000000");
    }
    if (phase_ == Phase::Peers && announced_ && ready_peers_ == 15)
      phase_ = Phase::Ready;
    return;
  }
  if (phase_ == Phase::Tables) {
    if (initial_configuration_active_ && frame.id == 0x793) {
      configuration(frame, now);
      return;
    }
    for (size_t s = size_t(stage_); s < stages_.size(); ++s)
      for (size_t i = 0; i < stages_[s].peers.size(); ++i) {
        const auto &peer = stages_[s].peers[i].frame;
        if (!stages_[s].seen[i] && peer.id == frame.id && frame.length == 8 &&
            peer.data == frame.data) {
          stages_[s].seen[i] = true;
          // The captured initial startup interleaves seven configuration
          // exchanges at this verified PM table marker, not after all tables.
          if (frame.id == 0x1ec42040 && frame.data == Identity{{1, 3}} &&
              !initial_configuration_active_ && !initial_configuration_done_) {
            initial_configuration_active_ = true;
            step_ = 0;
            page_open_ = true;
            deadline_ = now + 1000;
            send_hex(0x780, requests[0]);
          }
          return;
        }
      }
    return;
  }
  if (now >= deadline_) {
    fail("Module enumeration timed out");
    return;
  }
  if (!initial_ && !advertising_ && !frame.length && frame.id >= 0x1f800010 &&
      frame.id <= 0x1f800030) {
    if (frame.id != 0x1f800010 || stages_.empty()) {
      fail("Unexpected module enumeration request");
      return;
    }
    initial_ = true;
    peers_ = {};
    discovery_ended_ = false;
  }
  if (!initial_) {
    if (advertising_)
      return;
    if (frame.id == 0x7b0 && !frame.length)
      discovery_ended_ = true;
    if (!frame.length && (frame.id & 0xff000000u) == 0x1f000000u) {
      const unsigned part = (frame.id >> 20) & 15, slot = (frame.id >> 16) & 15;
      if (part < 8 && slot == 0 &&
          uint8_t(frame.id >> 8) == profile_.keys[part]) {
        fail("Another device announces slot 0");
        return;
      }
      if (part < 8 && slot >= 1 && slot <= 4) {
        auto &identity = peers_[slot];
        if (part == 0 && uint8_t(frame.id >> 8) != profile_.keys[0]) {
          identity.clear();
          return;
        }
        if (part > 0 && identity.empty())
          return;
        if (uint8_t(frame.id >> 8) != profile_.keys[part]) {
          // During network re-enumeration these are provisional slot numbers.
          // Do not configure anything from them; await the explicit enumeration
          // request or a complete profile-matching registered discovery.
          identity.clear();
          return;
        }
        if (part == 0)
          identity.clear();
        if (identity.size() != part) {
          if (part < identity.size() && identity[part] == uint8_t(frame.id))
            return;
          identity.clear();
          return;
        }
        identity.push_back(uint8_t(frame.id));
        if (identity.size() == 8 &&
            !std::equal(identity.begin(), identity.end(),
                        profile_.identities[slot].begin())) {
          identity.clear();
          return;
        }
      }
    }
    bool complete = true;
    for (unsigned i = 1; i <= 4; ++i)
      complete &= peers_[i].size() == 8;
    if (discovery_ended_ && complete && !normal_confirmed_) {
      normal_confirmed_ = true;
      next_ = now + 21;
    }
    return;
  }
  if (enumerated_ && frame.id >= 0x1fb00001 && frame.id <= 0x1fb00004 &&
      frame.length == 8) {
    const unsigned slot = frame.id - 0x1fb00000;
    if (frame.data != profile_.identities[slot]) {
      fail("Enumerated peer identity differs from profile");
      return;
    }
    identities_seen_.insert(slot);
    if (identities_seen_.size() == 4) {
      restart_latched_ = true;
      phase_ = Phase::Tables;
      stage_started_ = now + 60;
      started_ = now;
      stage_ = sent_ = 0;
      return;
    }
  }
  if (frame.id == 0x7b0 && !frame.length)
    advertising_ = false;
  if (!frame.length && (frame.id & 0xffff0000u) == 0x1f930000u)
    words_.insert(uint16_t(frame.id));
  if (!frame.length && frame.id >= 0x1f800010 && frame.id <= 0x1f800013) {
    if (++responses_ > 32) {
      fail("Repeated module enumeration requests");
      return;
    }
    const unsigned index = frame.id - 0x1f800010, offset = (3 - index) * 2;
    serial_parts_ |= 1u << index;
    const uint16_t word = profile_.identity[offset] |
                          (uint16_t(profile_.identity[offset + 1]) << 8);
    send(empty(0x1f900000u | (index << 16) | word));
    return;
  }
  if (frame.id == 0x1f800020 && !frame.length) {
    if (serial_parts_ != 15) {
      fail("Incomplete module enumeration");
      return;
    }
    const uint16_t own =
        profile_.identity[0] | (uint16_t(profile_.identity[1]) << 8);
    auto peers = words_;
    peers.erase(own);
    if (peers != profile_.arbitration_words) {
      fail("Module arbitration differs from profile");
      return;
    }
    unsigned rank = 0;
    for (auto word : peers)
      if (word < own)
        ++rank;
    metadata_sent_ = true;
    send(empty(0x1fa00010u | rank));
    return;
  }
  if (frame.id == 0x1f800030 && !frame.length && metadata_sent_) {
    enumerated_ = true;
    send(payload(0x1fb00000, profile_.identity));
  }
}
} // namespace rnetbridge
