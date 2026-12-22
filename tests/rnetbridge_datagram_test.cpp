#include "../rnetbridge/core/datagram_wire.hpp"
#include <cassert>
#include <iostream>
using namespace rnetbridge;
int main() {
  DatagramWire sender, receiver;
  CanFrame frame, decoded;
  DatagramWire::Kind kind;
  auto hb = sender.encode(DatagramWire::Heartbeat, {}, 1000);
  assert(receiver.accept(hb.data(), hb.size(), 500, kind, decoded));
  assert(receiver.ready() && !receiver.expired(750) && receiver.expired(751));
  assert(!receiver.accept(hb.data(), hb.size(), 500, kind, decoded));
  frame.id = 2;
  frame.extended = true;
  frame.remote = true;
  frame.length = 8;
  frame.data = {1, 2, 3, 4, 5, 6, 7, 8};
  auto p = sender.encode(DatagramWire::Frame, frame, 1001);
  assert(receiver.accept(p.data(), p.size(), 501, kind, decoded));
  assert(kind == DatagramWire::Frame && decoded.id == 2 && decoded.extended &&
         decoded.remote && decoded.length == 8 && decoded.data == frame.data);
  for (size_t size : {size_t(0), size_t(31), size_t(33)})
    assert(!receiver.accept(p.data(), size, 501, kind, decoded));
  sender.encode(DatagramWire::Heartbeat, {}, 1002); // lost
  p = sender.encode(DatagramWire::Frame, frame, 1003);
  assert(!receiver.accept(p.data(), p.size(), 503, kind, decoded));
  for (int fault = 0; fault < 10; ++fault) {
    DatagramWire a, b;
    auto first = a.encode(DatagramWire::Heartbeat, {}, 1000);
    assert(b.accept(first.data(), first.size(), 500, kind, decoded));
    auto bad = a.encode(DatagramWire::Frame, frame, 1001);
    if (fault == 0)
      bad[0] = 0;
    if (fault == 1)
      bad[4] = 4;
    if (fault == 2)
      bad[5] = 4;
    if (fault == 3)
      bad[7] = 9;
    if (fault == 4)
      bad[8] = 0xff;
    if (fault == 5)
      bad[5] = 0, bad[10] = 0xff;
    if (fault == 6)
      bad[4] = DatagramWire::Heartbeat; // nonempty heartbeat
    if (fault == 7)
      bad[4] = DatagramWire::Error;
    if (fault == 8)
      bad[12] = 0xff; // timestamp outside int64
    assert(!b.accept(bad.data(), bad.size(), fault == 9 ? 752 : 501, kind,
                     decoded));
  }
  DatagramWire a, b;
  auto early = a.encode(DatagramWire::Frame, frame, 1000);
  assert(!b.accept(early.data(), early.size(), 500, kind, decoded));
  std::cout << "Datagram ordering, expiry, flags, bounds and heartbeat "
               "validation passed\n";
}
