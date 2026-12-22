#include "../rnetbridge/core/bgm.hpp"
#include <cassert>
#include <iostream>
using namespace rnetbridge;
class MemoryCan : public CanTransport {
public:
  bool online = true;
  std::vector<CanFrame> sent;
  void poll(int64_t) override {}
  bool connected() const override { return online; }
  bool receive(CanFrame &) override { return false; }
  bool send(const CanFrame &f) override {
    if (!online)
      return false;
    sent.push_back(f);
    return true;
  }
};
CanFrame f(uint32_t id, std::initializer_list<uint8_t> v = {}) {
  CanFrame out;
  out.id = id;
  out.extended = id > 0x7ff;
  out.length = v.size();
  std::copy(v.begin(), v.end(), out.data.begin());
  return out;
}
void action(Bgm &b, int op, int64_t t, int x = 0, int y = 0, int value = 0,
            uint32_t epoch = 7) {
  b.command({epoch, t, uint8_t(op), uint8_t(value), int8_t(x), int8_t(y)}, t);
}
void takeover(Bgm &b, int64_t t) {
  action(b, 1, t);
  b.receive(f(0x053, {0x10, 7, 0, 2}), t + 1);
  b.receive(f(0x053, {0x80, 7, 0, 1}), t + 2);
  b.receive(f(0x063, {0x10, 0, 0, 2}), t + 3);
  b.receive(f(0x063, {0x80, 0, 0, 0x80}), t + 4);
  assert(b.owned());
}
void returned(Bgm &b, int64_t t) {
  b.receive(f(0x063, {0x50, 0, 0, 2}), t);
  b.receive(f(0x063, {0x80, 0, 0, 0x10}), t + 1);
  b.receive(f(0x053, {0x10, 0, 0, 2}), t + 2);
  b.receive(f(0x053, {0x81, 0, 0, 1}), t + 3);
  b.receive(f(0x063, {0x11, 0, 0, 2}), t + 4);
  b.receive(f(0x063, {0x80, 0, 0, 0x80}), t + 5);
  assert(!b.owned());
}
int main() {
  // A healthy neutral BLE lease must outlive the reported five-second window.
  // Refresh both independent sources; stale input must still return control.
  {
    MemoryCan sustainedBus;
    Bgm sustained(sustainedBus, BgmConfig{});
    sustained.session(true, 7, 0);
    sustained.receive(f(0x00e), 1);
    sustained.tick(true, 1);
    takeover(sustained, 2);
    for (int64_t now = 10; now <= 10000; now += 10) {
      if (now % 100 == 0)
        sustained.receive(f(0x00e), now);
      if (now == 10 || now % 50 == 0)
        action(sustained, 8, now);
      sustained.tick(true, now);
      assert(sustained.owned());
      assert((sustained.status(now)[1] & (4 | 8 | 32)) == (4 | 8 | 32));
      assert(sustainedBus.sent.back().id == 0x02000000);
      assert(sustainedBus.sent.back().data[0] == 0 &&
             sustainedBus.sent.back().data[1] == 0);
    }
    sustained.receive(f(0x00e), 10251);
    sustained.tick(true, 10251);
    assert(!sustained.owned());
    assert(sustainedBus.sent.back().id == 0x060 &&
           sustainedBus.sent.back().data[0] == 0x40);
  }
  MemoryCan bus;
  BgmConfig config;
  config.axes[0] = true;
  config.functions[0].insert(59);
  Bgm b(bus, config);
  b.session(true, 7, 0);
  b.receive(f(0x00e, {}), 1);
  b.tick(true, 1);
  assert(b.available(1));
  assert(bus.sent.empty());
  takeover(b, 2);
  // No displaced input before a fresh neutral sample after ownership.
  action(b, 8, 7, 30, 40);
  b.tick(true, 7);
  assert(b.status(7)[6] == 0);
  action(b, 8, 8);
  action(b, 8, 9, 30, 40);
  b.tick(true, 20);
  assert(b.status(20)[6] == 30 && b.status(20)[7] == 40);
  assert(bus.sent.back().id == 0x02000000 && bus.sent.back().data[0] == 30);
  auto n = bus.sent.size();
  action(b, 10, 21, 0, 0, 62);
  assert(bus.sent.size() == n);
  action(b, 8, 22);
  action(b, 10, 23, 0, 0, 59);
  assert(bus.sent.back().id == 0x0c000404);
  // Old BLE epoch and stale commands cannot take control or change speed.
  int speed = b.speed();
  action(b, 5, 24, 0, 0, 100, 6);
  assert(b.speed() == speed);
  b.command({7, 0, 5, 100, 0, 0}, 300);
  assert(b.speed() == speed);
  // BLE input watchdog neutralizes immediately and completes return.
  b.receive(f(0x00e, {}), 270);
  b.tick(true, 274);
  assert(bus.sent[bus.sent.size() - 2].id == 0x02000000);
  assert(bus.sent[bus.sent.size() - 2].data[0] == 0 &&
         bus.sent[bus.sent.size() - 2].data[1] == 0);
  returned(b, 275);
  n = bus.sent.size();
  b.tick(true, 290);
  assert(bus.sent.size() == n);
  // Reconnection never takes control automatically; CAN loss invalidates lease.
  b.session(false, 8, 291);
  b.session(true, 9, 292);
  n = bus.sent.size();
  b.tick(true, 293);
  assert(bus.sent.size() == n);
  action(b, 1, 294, 0, 0, 0, 7);
  assert(bus.sent.size() == n);
  bus.online = false;
  b.tick(false, 295);
  assert(!b.available(295));
  bus.online = true;
  b.receive(f(0x00e, {}), 296);
  b.tick(true, 296);
  assert(!b.owned());
  // The metadata uses measured CAN values, with expiry.
  b.receive(f(0x140c0301, {40, 0}), 300);
  assert(b.speedKmh(300) == 0.4);
  assert(b.speedKmh(1300) < 0);
  b.receive(f(0x1c0c0300, {72}), 300);
  assert(b.battery(300) == 72);
  assert(b.battery(5300) == -1);
  b.receive(f(0x1c300204, {10, 0, 0, 0, 5, 0, 0, 0}), 300);
  assert(b.distanceValid(300) && b.total() == 10 && b.trip() == 5);
  // Pause is accepted during missing CAN and survives the next link.
  action(b, 6, 301, 0, 0, 0, 9);
  assert(b.status(301)[1] & 16);
  assert(!b.available(301));
  action(b, 7, 302, 0, 0, 0, 9);
  assert(b.available(302));
  // Mode changes preserve the suspend barrier and require fresh neutral input.
  MemoryCan seatBus;
  config.axes[3] = true;
  Bgm seatBgm(seatBus, config);
  seatBgm.session(true, 7, 0);
  seatBgm.receive(f(0x00e, {}), 1);
  seatBgm.tick(true, 1);
  takeover(seatBgm, 2);
  action(seatBgm, 8, 7);
  action(seatBgm, 3, 8);
  assert(seatBus.sent.back().id == 0x060 &&
         seatBus.sent.back().data[0] == 0x40);
  seatBgm.receive(f(0x063, {0x50, 0, 0, 2}), 9);
  seatBgm.receive(f(0x063, {0x80, 0, 0, 0x10}), 10);
  assert(seatBus.sent.back().id == 0x060 &&
         seatBus.sent.back().data[1] == 0x71);
  seatBgm.receive(f(0x063, {0x10, 1, 0, 2}), 11);
  seatBgm.receive(f(0x063, {0x80, 1, 0, 0x80}), 12);
  assert(seatBgm.mode() == 1 && seatBgm.owned());
  action(seatBgm, 8, 13);
  action(seatBgm, 8, 14, 0, 100);
  assert(seatBgm.status(14)[7] == 0); // No confirmed seat drawing yet.
  seatBgm.receive(f(0x0c180400, {2, 2}), 15);
  seatBgm.receive(f(0x0c180401, {0x20, 1, 1}), 16);
  seatBgm.receive(f(0x0c180401, {0x37, 1, 1}), 17);
  seatBgm.receive(f(0x0c180401, {0x38, 1, 1}), 18);
  seatBgm.receive(f(0x0c180400, {2, 1}), 19);
  action(seatBgm, 8, 20);
  action(seatBgm, 8, 21, 0, 100);
  assert(seatBgm.status(21)[7] == 100);
  action(seatBgm, 8, 22, 100, 100);
  assert(!(seatBgm.status(22)[1] & 32));
  // Delayed takeover confirmation after BLE loss must initiate return only.
  MemoryCan delayedBus;
  Bgm delayed(delayedBus, config);
  delayed.session(true, 7, 0);
  delayed.receive(f(0x00e, {}), 1);
  delayed.tick(true, 1);
  action(delayed, 1, 2);
  delayed.session(false, 8, 3);
  delayed.receive(f(0x053, {0x10, 7, 0, 2}), 4);
  delayed.receive(f(0x053, {0x80, 7, 0, 1}), 5);
  delayed.receive(f(0x063, {0x10, 0, 0, 2}), 6);
  delayed.receive(f(0x063, {0x80, 0, 0, 0x80}), 7);
  assert(!delayed.owned());
  assert(delayedBus.sent.back().id == 0x060 &&
         delayedBus.sent.back().data[0] == 0x40);
  std::cout << "BGM BLE/CAN: takeover, neutral barrier, whitelist, epochs, "
               "watchdog, return, reconnect and telemetry passed\n";
}
