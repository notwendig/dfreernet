#include "../rnetbridge/core/registration.hpp"
#include "../rnetbridge/main/enrollment_profile.generated.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>

using namespace rnetbridge;
class MemoryCan final : public CanTransport {
public:
  bool online = true;
  std::vector<CanFrame> sent;
  void poll(int64_t) override {}
  bool connected() const override { return online; }
  bool receive(CanFrame &) override { return false; }
  bool send(const CanFrame &frame) override {
    sent.push_back(frame);
    return online;
  }
};
CanFrame data(uint32_t id, Identity bytes = {}, uint8_t length = 8) {
  return {id, length, id > 0x7ff, false, bytes};
}
void configuration(Registration &r, int64_t &time) {
  const Identity replies[] = {{{0x40, 0x80}}, {{0x20, 0x80, 0, 0, 0x10}},
                              {{0x40, 0x81}}, {{0x20, 0x8f}},
                              {{0x40, 0x81}}, {{0x20, 0x8f}},
                              {{0x40, 0x80}}};
  for (int i = 0; i < 7; ++i) {
    auto value = replies[i];
    if (i == 3 || i == 5)
      std::copy(enrollment_profile.configuration[i == 3 ? 0 : 1].begin(),
                enrollment_profile.configuration[i == 3 ? 0 : 1].end(),
                value.begin() + 4);
    r.receive(data(0x793, value), ++time);
  }
}
int main() {
  MemoryCan bus;
  Registration r(enrollment_profile, bus);
  r.tick(0);
  assert(!r.ready() && bus.sent.empty());
  r.receive(data(0x00c, {}, 0), 0);
  r.tick(199);
  assert(bus.sent.empty());
  r.tick(200);
  assert(bus.sent.size() == 8);
  for (unsigned slot = 1; slot <= 4; ++slot)
    for (unsigned part = 0; part < 8; ++part) {
      const auto id = 0x1f000000u | (part << 20) | (slot << 16) |
                      (uint32_t(enrollment_profile.keys[part]) << 8) |
                      enrollment_profile.identities[slot][part];
      r.receive(data(id, {}, 0), 210 + slot * 8 + part);
    }
  r.receive(data(0x7b0, {}, 0), 260);
  r.tick(280);
  assert(bus.sent.size() == 8);
  r.tick(281);
  assert(bus.sent.back().id == 0x780);
  assert(bus.sent.back().data[0] == 0x23);
  int64_t time = 282;
  configuration(r, time);
  assert(bus.sent.back().data[1] == 0x40 && !r.ready());
  r.receive(data(0x793, {{0x20, 0x40}}), ++time);
  r.receive(data(0x793, {{0x20, 0x50}}), ++time);
  for (unsigned slot = 1; slot <= 4; ++slot)
    r.receive(data(0x40 + slot, {}, 4), ++time);
  assert(bus.sent.back().id == 0x40 && bus.sent.back().data[0] == 0x80);
  for (unsigned slot = 1; slot <= 4; ++slot)
    r.receive(data(0x40 + slot, {{0x80}}, 4), ++time);
  assert(r.ready());
  for (const auto &frame : bus.sent)
    assert(frame.id != 0x02000000);
  bus.online = false;
  r.tick(++time);
  assert(!r.ready());
  bus.online = true;
  r.tick(++time);
  assert(!r.ready());

  r.reset();
  bus.sent.clear();
  time = 0;
  r.tick(time);
  for (int i = 0; i < 2; ++i) {
    r.receive(data(0x00e, enrollment_profile.identities[1]), ++time);
    r.receive(data(0x03c30f0f, {{0x87, 0x87}}, 2), ++time);
  }
  assert(bus.sent.back().id == 0x78f);
  for (int index = 0; index < 8; ++index) {
    Identity reply{{0x2f, uint8_t(0xc8 + index % 2), 0, 0}};
    std::copy_n(enrollment_profile.identities[1 + index / 2].begin() +
                    (index % 2) * 4,
                4, reply.begin() + 4);
    r.receive(data(0x791 + index / 2, reply), ++time);
  }
  configuration(r, time);
  Identity flags{{0x20, 0x40, 0, 0}}, profiles{{0x20, 0x50, 0, 0}};
  std::copy(enrollment_profile.flags.begin(), enrollment_profile.flags.end(),
            flags.begin() + 4);
  std::copy(enrollment_profile.profiles.begin(),
            enrollment_profile.profiles.end(), profiles.begin() + 4);
  r.receive(data(0x793, flags), ++time);
  r.receive(data(0x793, profiles), ++time);
  if (enrollment_profile.verify_jsm) {
    r.receive(data(0x791, {{0x2f, 0xc7, 0, 0, 2}}), ++time);
    std::array<uint8_t, 28> registration{};
    registration[2] = 1;
    registration[3] = 5;
    registration[6] = 3;
    registration[23] = 2;
    std::copy(enrollment_profile.keys.begin(), enrollment_profile.keys.end(),
              registration.begin() + 14);
    for (int i = 0; i < 7; ++i) {
      r.receive(data(0x791, {{0x4f, 0, 1, 0}}), ++time);
      Identity reply{{0x2f, 4, 1, 0}};
      std::copy_n(registration.begin() + i * 4, 4, reply.begin() + 4);
      r.receive(data(0x791, reply), ++time);
    }
  }
  assert(r.ready());
  r.receive(data(0x02000000, {}, 2), ++time);
  assert(!r.ready());
  // Enrollment RTR requests must have the same empty-payload semantics as
  // CanObserver::protocolFrame in the established Linux implementation.
  r.reset();
  bus.sent.clear();
  r.tick(0);
  r.receive(data(0x00c, {}, 0), 0);
  r.tick(200);
  auto request = data(0x1f800010, {}, 0);
  request.remote = true;
  r.receive(request, 201);
  assert(bus.sent.back().id == 0x1f900000u);
  assert(!bus.sent.back().remote && bus.sent.back().length == 0);
  for (unsigned index = 1; index < 4; ++index) {
    request.id = 0x1f800010 + index;
    request.length = 8; // Ignore requested RTR DLC.
    r.receive(request, 202 + index);
    unsigned offset = (3 - index) * 2;
    unsigned word = enrollment_profile.identity[offset] |
                    (unsigned(enrollment_profile.identity[offset + 1]) << 8);
    assert(bus.sent.back().id == (0x1f900000u | (index << 16) | word));
  }
  request.id = 2;
  request.extended = false;
  r.receive(request, 210);
  assert(!r.ready());
  // Transitional discovery can reuse a slot while the network decides to
  // enumerate. It must not abort before the explicit enumeration request;
  // configuration still requires all final peer identities to match.
  r.reset();
  bus.sent.clear();
  r.tick(0);
  r.receive(data(0x00c, {}, 0), 0);
  r.tick(200);
  for (unsigned part : {0u, 1u, 1u}) {
    unsigned byte = part ? unsigned(part == 1 ? 4 : 0) : 6;
    auto provisional =
        data(0x1f000000u | (part << 20) | (3u << 16) |
                 (unsigned(enrollment_profile.keys[part]) << 8) | byte,
             {}, 0);
    provisional.remote = true;
    r.receive(provisional, 210 + part);
  }
  r.receive(data(0x7b0, {}, 0), 220);
  r.receive(data(0x1f800010, {}, 0), 221);
  assert(bus.sent.back().id ==
         (0x1f900000u | enrollment_profile.identity[6] |
          (unsigned(enrollment_profile.identity[7]) << 8)));
  for (unsigned index = 1; index < 4; ++index)
    r.receive(data(0x1f800010 + index, {}, 0), 222 + index);
  for (auto word : enrollment_profile.arbitration_words)
    r.receive(data(0x1f930000u | word, {}, 0), 230);
  r.receive(data(0x1f800020, {}, 0), 231);
  assert(bus.sent.back().id >= 0x1fa00010 && bus.sent.back().id <= 0x1fa00014);
  r.receive(data(0x1f800030, {}, 0), 232);
  assert(bus.sent.back().id == 0x1fb00000);
  for (unsigned slot = 1; slot <= 4; ++slot)
    r.receive(data(0x1fb00000 + slot, enrollment_profile.identities[slot]),
              233 + slot);
  time = 240;
  size_t record_index = 0;
  bool initial_configuration = false, marker_seen = false;
  const auto table_origin = enrollment_profile.records.front().offset;
  while (time < 29000 && !r.restartRequired()) {
    while (record_index < enrollment_profile.records.size() &&
           time >= 300 + enrollment_profile.records[record_index].offset -
                       table_origin) {
      const auto &record = enrollment_profile.records[record_index++];
      if (((record.frame.id >> 16) & 15) != 0) {
        marker_seen |= record.frame.id == 0x1ec42040 &&
                       record.frame.data == Identity{{1, 3}};
        r.receive(record.frame, time);
      }
    }
    r.tick(time);
    assert(r.error()[0] == 0);
    if (!initial_configuration &&
        std::any_of(bus.sent.begin(), bus.sent.end(),
                    [](const auto &frame) { return frame.id == 0x780; })) {
      assert(marker_seen);
      configuration(r, time);
      initial_configuration = true;
      assert(!r.ready());
    }
    time += 5;
  }
  assert(initial_configuration && r.restartRequired() && !r.ready());
  assert(std::count_if(bus.sent.begin(), bus.sent.end(), [](const auto &frame) {
           return frame.id == 0x780;
         }) == 7);
  for (const auto &frame : bus.sent)
    assert(frame.id != 0x78f && frame.id != 0x02000000);
  const auto query_position =
      std::find_if(bus.sent.begin(), bus.sent.end(),
                   [](const auto &frame) { return frame.id == 0x780; });
  const auto completion_position =
      std::find_if(bus.sent.begin(), bus.sent.end(),
                   [](const auto &frame) { return frame.id == 0x1ec0fff0; });
  assert(query_position < completion_position);
  assert(r.restartBarrier());
  bus.online = false;
  r.tick(++time);
  bus.online = true;
  r.tick(++time);
  assert(r.restartRequired() && !r.ready());
  Registration rebooted(enrollment_profile, bus);
  rebooted.requireRestart();
  rebooted.tick(time);
  assert(rebooted.restartRequired() && !rebooted.ready());
  const auto before_rebooted = bus.sent.size();
  for (int i = 0; i < 2; ++i) {
    rebooted.receive(data(0x00e, enrollment_profile.identities[1]), ++time);
    rebooted.receive(data(0x03c30f0f, {{0x87, 0x87}}, 2), ++time);
  }
  rebooted.tick(time);
  assert(rebooted.restartRequired() && bus.sent.size() == before_rebooted);

  const auto sent_before_restart = bus.sent.size();
  r.receive(data(0x00e, enrollment_profile.identities[1]), ++time);
  r.tick(time + 10000);
  assert(r.restartRequired() && !r.ready() &&
         bus.sent.size() == sent_before_restart);
  // Only a new physical boot with all matching registered peers allows config.
  r.receive(data(0x00c, {}, 0), time += 11000);
  r.tick(time += 200);
  for (unsigned slot = 1; slot <= 4; ++slot)
    for (unsigned part = 0; part < 8; ++part) {
      const auto id = 0x1f000000u | (part << 20) | (slot << 16) |
                      (unsigned(enrollment_profile.keys[part]) << 8) |
                      enrollment_profile.identities[slot][part];
      r.receive(data(id, {}, 0), ++time);
    }
  r.receive(data(0x7b0, {}, 0), ++time);
  r.tick(time += 21);
  assert(bus.sent.back().id == 0x780);
  configuration(r, time);
  assert(!r.ready());
  r.receive(data(0x793, {{0x20, 0x40}}), ++time);
  r.receive(data(0x793, {{0x20, 0x50}}), ++time);
  for (unsigned slot = 1; slot <= 4; ++slot)
    r.receive(data(0x40 + slot, {}, 4), ++time);
  for (unsigned slot = 1; slot <= 4; ++slot)
    r.receive(data(0x40 + slot, {{0x80}}, 4), ++time);
  assert(r.ready());
  std::cout << "Registration: RTR, full enumeration/tables, persistent restart "
               "barrier, "
               "registered startup, resume, collision and link loss passed\n";
}
