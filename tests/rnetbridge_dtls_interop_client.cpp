// Run the actual firmware transport with only clock/socket/SDK host shims.
#include "../rnetbridge/main/can_transport.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
namespace rnetbridge {
std::unique_ptr<CanTransport> make_dtls_can_transport();
}
int main() {
  if (!std::getenv("RNETBRIDGE_TEST_KEY") ||
      !std::getenv("RNETBRIDGE_TEST_PORT"))
    return 2;
  auto transport = rnetbridge::make_dtls_can_transport();
  const auto start = std::chrono::steady_clock::now();
  bool sent = false;
  while (std::chrono::steady_clock::now() - start < std::chrono::seconds(5)) {
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
                         std::chrono::steady_clock::now().time_since_epoch())
                         .count();
    transport->poll(now);
    if (transport->connected() && !sent) {
      rnetbridge::CanFrame frame;
      frame.id = 2;
      frame.extended = true;
      frame.remote = true;
      frame.length = 8;
      frame.data = {1, 2, 3, 4, 5, 6, 7, 8};
      if (!transport->send(frame))
        return 3;
      sent = true;
    }
    rnetbridge::CanFrame received;
    if (transport->receive(received)) {
      if (!sent || received.id != 3 || !received.extended || received.remote ||
          received.length != 3 || received.data[0] != 9 ||
          received.data[1] != 8 || received.data[2] != 7)
        return 4;
      std::cout << "Firmware Mbed TLS/OpenSSL bidirectional DTLS "
                   "interoperability passed\n";
      return 0;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  std::cerr << "Firmware DTLS interoperability timed out\n";
  return 1;
}
