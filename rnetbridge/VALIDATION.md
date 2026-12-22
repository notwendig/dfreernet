# rnetbridge validation — 2026-12-22

Firmware: ESP-IDF 6.1.1, rnetbridge 0.3.0, Waveshare ESP32-S3-CAN-2CH-U.
Host: nadhh, can0 at 125 kbit/s, waveusbcan_b USB adapter.

## Working physical TLS/TCP installation

- Full initial registration verified in a passive CAN capture: all 275 profile
  table frames and seven marker-gated configuration exchanges. Configuration
  exchanges correctly occur during table transfer, followed by a mandatory
  power-cycle barrier persisted in NVS.
- Subsequent registered startup reached `BGM registration verified`,
  `bgm_registration_ready: true`, `bgm_control_ready: true`, `ble_active: true`.
  The operator confirmed no JSM fault and successful registration.
- Linux BLE-only BGM probe authenticated against rnetbridge, read matching
  metadata and received its metadata-command acknowledgement. Reported
  `control_enabled: true`, `owned: false`; no takeover was requested.
- The TLS gateway service remains active at 192.168.77.3:39020 with the ESP32
  at 192.168.77.26. Login autostart remains disabled.
- USB-CAN RX polling was changed from 20 ms to 1 ms and persisted in
  `/etc/modprobe.d/waveusbcan_b.conf`. Gateways now refuse waveusbcan_b intervals
  outside 1–2 ms. No CAN module reload or host reboot was required.

Earlier registration attempts caused JSM 8108; stopping the gateway and cycling
R-net cleared the fault. Corrections include RTR preservation/handling,
provisional discovery assignments, marker-gated initial configuration, persisted
restart barrier and lower transport latency. The evidence does not isolate a
single offending packet as the unique cause of every earlier fault.

ESP32 WLAN registration runs with BLE fully deinitialized. In the local RF
comparison, BLE coexistence produced 21–57 ms ping versus 1.4–3.1 ms without
BLE. BLE restarts only after registration; direct CAN keeps BLE active. The CAN
task runs on CPU1 at a 1 ms loop interval, and TLS draining does not stall on
socket-readiness checks when encrypted records are already buffered.

## Isolated checks

- Six CTest checks passed: portable BGM control, registration, datagram wire,
  BLE protocol, system tray and shared remote UI. Portable assertion-based tests
  explicitly retain assertions in release builds.
- Three Python TLS gateway tests passed, including real TLS-PSK bidirectional
  memory-CAN forwarding, flags/watchdog and USB RX polling validation.
- Four Python DTLS tests passed using real OpenSSL DTLS over loopback and an
  inherited Unix datagram memory-CAN: bidirectional EFF/RTR, receive watchdog,
  missing sequence, expired packet and wrong PSK. No physical CAN opened.
- The actual firmware DTLS implementation passed bidirectional interoperability
  with OpenSSL using ESP-IDF’s Mbed TLS 4 source built natively and small
  clock/socket shims. No physical CAN opened.
- Firmware builds successfully with DTLS selected, separate build directory and
  separate private sdkconfig. It has not replaced the working physical firmware.
- Full-profile real-ESP32 memory-CAN bench passed: initial table/configuration
  exchange, required restart and subsequent ready state with BLE active. It used
  the production TLS gateway with injected memory-CAN and never opened can0.
- BLE radio lifecycle was tested on real ESP32 across repeated complete stop/start
  cycles, including clean disconnect of an authenticated Linux client.
- Direct CAN branch compiled against ESP-IDF; physical direct-CAN testing is pending.
- The common Qt client builds for Linux and Android. Android APK was installed on
  Galaxy SM-X236B; live Android pairing and final on-device visual review remain pending.

## Limits

No physical driving, seating movement or control takeover was tested. Those
behaviors have portable offline regression coverage only. DTLS wheelchair
registration and its latency/recovery under actual WLAN loss remain pending.
UDP intentionally terminates the application session on lost/reordered records
rather than retransmitting CAN commands. See [DTLS operation](UDP.md).

UI configuration currently comes from the fingerprint-matched Linux cache;
a complete automatic configuration-reader port to ESP32 remains outstanding.
Private profiles, credentials and generated headers stay ignored. This report
contains no secrets. No automatic takeover is enabled by connecting BLE.
