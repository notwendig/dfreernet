# Secured UDP transport

DTLS/UDP is an additional choice alongside TLS/TCP and Direct CAN_1. Registration
and BGM control remain on rnetbridge; Linux forwards CAN. Building this option
does not switch the running TLS/TCP gateway.

## Dependencies and build

Fedora needs CMake, GCC-C++ and OpenSSL development files:

```bash
sudo dnf install cmake gcc-c++ openssl-devel
cmake -S rnetbridge/host -B build/rnetbridge-dtls
cmake --build build/rnetbridge-dtls -j4
build/rnetbridge-dtls/rnetbridge_dtls_gateway --help
```

ESP-IDF 6.1.1 includes Mbed TLS with DTLS support; no extra ESP32 cryptographic
library is needed. From `rnetbridge`:

```bash
source ~/.espressif/tools/activate_idf_v6.1.1.sh
idf.py menuconfig
# rnetbridge → CAN transport → Authenticated WLAN gateway (DTLS/UDP)
# Gateway host: 192.168.77.3; Gateway DTLS port: 39021
# Gateway PSK: existing private 64-digit hexadecimal key
idf.py build
```

DTLS requires an IPv4 host address. Both endpoints bind the same UDP port, 39021
by default. The gateway accepts only its configured peer; reserve the ESP32 IP
in DHCP. Adjust `--peer` and the unit for other addresses. NAT with port
translation is unsupported. Allow UDP/39021 through the firewall only for the
ESP32. Never place production keys in command-line arguments or tracked files.

## Controlled switchover

Power off the wheelchair first. Stop the previous gateway, flash DTLS firmware
and start exactly one gateway. The shared exclusive can0 lease prevents TCP,
UDP and the legacy direct-CAN BGM from running concurrently.

```bash
systemctl --user stop rnetbridge-gateway
# In rnetbridge, after selecting and building DTLS:
idf.py -p /dev/ttyACM0 flash
# Back in the project root:
install -Dm644 rnetbridge/host/rnetbridge-dtls-gateway.service ~/.config/systemd/user/rnetbridge-dtls-gateway.service
systemctl --user daemon-reload
systemctl --user start rnetbridge-dtls-gateway
journalctl --user -u rnetbridge-dtls-gateway -f
```

The unit is not automatically enabled. Power on R-net only after DTLS is
connected and check registration. There is no automatic control takeover.
HTTP status reports `transport: "dtls-udp"` alongside existing registration/BLE
states. BLE stays off during Wi-Fi registration; reconnect the app afterwards
if necessary.

To restore TCP, power off first, stop DTLS, select TLS/TCP in menuconfig,
build/flash and start `rnetbridge-gateway`. There is no automatic protocol fallback.

## Protocol and failure behavior

- DTLS 1.2, PSK-AES128-GCM-SHA256, 256-bit PSK, identity `rnetbridge`.
  OpenSSL on Linux and Mbed TLS on ESP32 provide encryption, authentication,
  replay protection and handshake retransmissions.
- One configured peer per gateway. Linux connects its UDP socket to that IP/port
  before the DTLS handshake; SocketCAN opens only after authentication and a valid
  first application heartbeat. Gateway session resumption is disabled. Handshake
  deadline: 5 seconds.
- Each DTLS application record contains exactly one 32-byte packet: `RBC3`,
  type u8 (1 CAN / 2 heartbeat / 3 error), flags u8 (EFF=1, RTR=2), DLC u16,
  CAN ID u32, monotonic milliseconds u64, sequence u32, eight payload bytes.
  Multibyte numbers are big endian. TLS/TCP keeps its unchanged RBC2 format.
- Each direction starts with heartbeat and sequence 1. The first message
  establishes relative clock offset. Timestamps must not decrease; allowed age
  relative to that offset is −50 to +250 ms. Heartbeats every 50 ms; more than
  250 ms without a valid message closes the session. Clock synchronization is unnecessary.
- Missing or reordered application sequence numbers close the session. CAN
  commands are never retransmitted or delivered from a previous session.
  DTLS may discard encrypted duplicates; subsequent gaps or the watchdog end
  the session. Sequence exhaustion also requires a fresh session.
- CAN errors, invalid DLC/flags/IDs, a full ESP32 receive queue or write failure
  disconnect. The gateway never silently drops a CAN frame. Registration and
  control lose their permission and must be checked again.
- USB-CAN driver `waveusbcan_b` must use `poll_interval_ms=1`; the gateway refuses
  values outside 1–2 ms. Persist this in `/etc/modprobe.d/waveusbcan_b.conf`.
  UDP does not eliminate driver polling latency.

UDP does not guarantee delivery. A single lost packet can therefore disconnect
and require registration again. This is not a guarantee of lower latency than
TCP; the variant needs validation on the actual installation.

## Tests and limits

```bash
python3 tests/rnetbridge_dtls_gateway_test.py
cmake --build build/RELEASE --target rnetbridge_datagram_test
ctest --test-dir build/RELEASE --output-on-failure -R '^rnetbridge_datagram$'
```

Python tests use actual OpenSSL DTLS over loopback and an inherited Unix datagram
socket as memory-CAN. They never open physical CAN. Coverage includes both
forwarding directions with EFF/RTR, wrong PSK, sequence gap, stale message and
receive watchdog. C++ tests additionally cover ordering, duplicates, bounds and
invalid packets, including release builds.

The actual firmware transport can also be tested natively against OpenSSL using
the same Mbed TLS source as ESP-IDF. Only clock/socket APIs and the local test
address are adapted; firmware transport code remains unchanged:

```bash
python3 rnetbridge/tools/test_dtls_interop.py --mbedtls-source "$IDF_PATH/components/mbedtls/mbedtls"
```

This bidirectional memory-CAN interoperability check also passed.

DTLS firmware and host gateway are built and tested in software. Wheelchair
registration over DTLS remains unvalidated; the working installation still uses
TLS/TCP. See [validation](VALIDATION.md).

Sources: [ESP-IDF Mbed TLS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/mbedtls.html),
[OpenSSL DTLS](https://docs.openssl.org/3.5/man7/ossl-guide-tls-introduction/).
