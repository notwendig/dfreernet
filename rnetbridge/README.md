# rnetbridge 0.3.0

ESP-IDF 6.1.1 / FreeRTOS application for Waveshare ESP32-S3-CAN-2CH-U.

## Architecture and scope

`nadhh can0 ↔ SocketCAN/TLS gateway ↔ Wi-Fi ↔ ESP32 registration`

The Linux gateway forwards all classic CAN frames in both directions, preserving
standard/extended identifiers, RTR and DLC. Its own transmissions are not echoed.
No CAN identifier filters are applied. CAN errors close the session. TLS 1.2
uses a private 256-bit PSK with AES-GCM. Heartbeats run every 50 ms; 250 ms of
inactivity disconnects the session. Stale data and queues are discarded on reconnect.

BGM registration runs on ESP32 against the transport-independent `CanTransport`
interface. It supports power-on registration and resuming an existing registration
using the private Linux BGM profile. Identities, configuration and existing JSM
registration are checked. Resume does not write EEPROM. An occupied BGM channel
aborts registration. Linux performs no registration.

Select **Direct CAN_1** in menuconfig for the final hardware transport: GPIO15 TX,
GPIO16 RX, 125 kbit/s. Registration code is unchanged. CAN_2/XL2515 is not used.
The direct driver has been compiled but has not been tested with physical ESP32 CAN.

Android and Linux communicate exclusively with rnetbridge over bidirectional
BLE. Firmware processes typed BLE controls, owns CAN takeover/return and enforces
the neutral barrier and input watchdog. Confirmed seating selection and measured
CAN telemetry are returned over BLE. See [architecture and limits](../docs/BGM-ARCHITECTURE.md).
`bgm_registration_ready` reports registration; `bgm_control_ready` reports current
CAN control availability. Connecting alone never requests takeover.

An optional [secured DTLS/UDP transport](UDP.md) is available. TLS/TCP remains
the default and the variant validated on the wheelchair.

## Installation and operation

Python with `ssl.HAS_PSK` is required (Python 3.15 on nadhh). Stop the legacy direct-CAN tool `qt_attendant_can_legacy` before starting the gateway.
The active Linux BGM uses only BLE and can run alongside the gateway.
Configure can0 for 125 kbit/s first.

```bash
cd /home/juergen/Projects/dfreernet
install -Dm644 rnetbridge/host/rnetbridge-gateway.service ~/.config/systemd/user/rnetbridge-gateway.service
systemctl --user daemon-reload
systemctl --user start rnetbridge-gateway
journalctl --user -u rnetbridge-gateway -f
```

The supplied service binds to `192.168.77.3:39020` on nadhh. Adjust address and
project path for other installations. Login autostart is disabled. Optionally
run `systemctl --user enable rnetbridge-gateway` if no legacy direct-CAN tool starts in parallel.

Private ignored files, never publish:

- `private/gateway.key`: 64 hexadecimal characters, mode 0600; enter the same PSK in menuconfig.
- `private/enrollment.json`: existing Linux BGM profile, mode 0600.
- `sdkconfig`: local Wi-Fi, BLE and gateway credentials.

For a new installation, generate the PSK once:

```bash
mkdir -p rnetbridge/private
(umask 077; openssl rand -hex 32 > rnetbridge/private/gateway.key)
install -m600 ~/.config/LocalRNet/qt_attendant/enrollment.json rnetbridge/private/enrollment.json
```

Do not overwrite existing keys. The build validates the profile and creates the
ignored `main/enrollment_profile.generated.hpp` header.

```bash
source ~/.espressif/tools/activate_idf_v6.1.1.sh
cd rnetbridge
idf.py menuconfig
# rnetbridge: Wi-Fi client, existing SSID/password, WLAN transport,
# gateway host/port/key and BGM registration.
idf.py build
idf.py -p /dev/ttyACM0 flash
```

Wi-Fi requires 2.4 GHz and reconnects automatically. HTTP status is available at
`http://<ESP32-IP>/api/status`. The current local DHCP address is `192.168.77.26`.
`transport_connected` reports the authenticated link; `registration_status`
reports progress and `bgm_registration_ready` confirms successful checks.
The USB console uses USB Serial/JTAG.

## Validation

```bash
python3 tests/rnetbridge_gateway_test.py
g++ -std=c++17 -Wall -Wextra -Werror tests/rnetbridge_registration_test.cpp rnetbridge/core/registration.cpp -o /tmp/rnetbridge-registration-test
/tmp/rnetbridge-registration-test
```

Tests cover bidirectional TLS forwarding, RTR/extended flags, invalid frames,
link watchdog, power-on registration, registered resume, collision and link loss.
Generate the private profile header with a firmware build first.

[Commissioning results and limitations](VALIDATION.md).

## Bluetooth Low Energy

ESP-IDF/NimBLE advertises **rnetbridge** alongside Wi-Fi. Toggle **Enable BGM BLE
service and CAN telemetry** in menuconfig. The default configuration enables
NimBLE and persistent bond storage in NVS.

For a shared local installation, enter the Linux BGM key (32 hex digits) in
**Existing BGM key** in `idf.py menuconfig`. The local installation uses
`~/.config/LocalRNet/qt_attendant/ble-key` and stores its value in the ignored
local `sdkconfig`. On startup, the configured key replaces a different key
already stored in NVS. The firmware contains this key for private installation.

Pair using the six-digit passcode printed on the USB console. The BGM app also
uses the existing challenge/HMAC-SHA256 protocol from
`../qt_attendant/ble_protocol.cpp`. If the configured key is empty, the firmware generates a random 16-byte key
on first startup, stores it in NVS and prints its 32 hexadecimal characters
once on USB. Save this key and provision it in the BGM app. Reboots reuse it.
Characteristics 3002 onward require encrypted, authenticated pairing. Status,
metadata and telemetry additionally require BGM authentication. Three invalid
HMACs disconnect the peer. Commands validate sequence, session generation and
a 200-ms freshness window.

Service UUID `32189cc0-67e2-4e1b-b743-13f88ba83000`. Characteristics share its
prefix, with the following final four hexadecimal digits.

| Suffix | Access | Payload |
| --- | --- | --- |
| 3001 | Read | 16-byte challenge |
| 3002 | Read/write | BGM authentication and server proof |
| 3003 | Write | Signed BGM commands |
| 3004 | Read/notify | Existing 20-byte BGM status every 50 ms |
| 3005 | Read/notify | Ordered BGM metadata fragments of up to 20 bytes |
| 3006 | Read/notify | Most recently received CAN frame in RNC1 format |
| 3007 | Read/notify | 20-byte bridge status, notified every second |

Enabled, Owned, Held and Remote flags reflect verified CAN/BLE state. Takeover,
return, mode and speed use confirmed CAN handshakes. Softkeys are limited to
stored assignments and supported functions. BLE exposes no arbitrary CAN sender.
Use the USB console passkey for first pairing.

CAN notifications coalesce frames to the latest frame per 50-ms interval.
The TLS gateway carries all CAN traffic. Reading 3006 before any CAN frame returns an ATT
error. Characteristic 3005 delivers data through notifications; direct reads
return an empty value.

Bridge status 3007 uses little-endian fields. Byte 0 is version 1, byte 1 bit 0
indicates a connected CAN transport, byte 2 is channel 1, and byte 3 is
0 when connected or 255 when disconnected. Bytes 4–7 hold received count, 8–11 dropped count,
and 12–19 uptime in milliseconds.


## Hardware reference

[Waveshare](https://docs.waveshare.com/ESP32-S3-CAN-2CH)

## Initial registration and fault 8108

Initial registration transfers the complete table profile. Only the verified
peer record `1EC42040#0103000000000000` enables the seven configuration
exchanges; these run while table transfer is still in progress. Once both
finish, control stays blocked until a new R-net power-on sequence. The restart
barrier is persisted in NVS across Wi-Fi loss and ESP32 restarts. Provisional
slot assignments never enable configuration access; RTR requests are handled.

Earlier hardware tests triggered JSM 8108. The corrected registration has since
been validated on the wheelchair: 275 table frames and seven configuration
exchanges, followed by restart and verified registration. The operator confirmed
no displayed fault. Reducing `waveusbcan_b poll_interval_ms` from 20 to 1 ms was
also decisive for receive latency. The TLS gateway is running; control takeover
and movement have not been tested.

The optional UDP variant is documented separately: [DTLS/UDP](UDP.md).

Import stored UI configuration using `python3 rnetbridge/tools/import_ui_config.py`. Each firmware build checks its fingerprint against the registration profile.

## Radio pause for the temporary Wi-Fi transport

ESP32-S3 shares RF time between Wi-Fi and BLE. Local ping measurements were
21–57 ms with BLE and 1.4–3.1 ms without an initialized BLE controller. Wi-Fi
RF preference alone did not sufficiently remove outliers. Serial arbitration
must therefore run without concurrent BLE activity.

With Wi-Fi transport, BLE stays off until R-net registration is confirmed.
A new CAN boot or lost registration ends the BLE session and fully deinitializes
the controller before further registration replies are sent. BLE starts again
after verified registration; reconnect the app and explicitly take control.
HTTP `ble_active` reports radio state. With direct CAN, BLE remains enabled
independently of registration.
