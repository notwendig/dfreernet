# BGM: BLE clients and rnetbridge

Android and Linux use the same Qt view and BLE client. BGM has no direct CAN
access and no Wi-Fi control channel.

```mermaid
flowchart LR
    A[Android BGM Qt] <-->|BLE commands and status| R[rnetbridge FreeRTOS]
    L[Linux BGM Qt] <-->|BLE commands and status| R
    R <-->|replaceable CAN transport| T{Transport}
    T <-->|current: authenticated Wi-Fi| G[nadhh gateway]
    G <-->|can0 125 kbit/s| C[R-net wheelchair]
    T <-->|final: direct CAN_1| C
```

The BLE clients are alternatives: one authenticated BGM operates rnetbridge at
a time. The final module stays attached to the wheelchair; nadhh, Wi-Fi and the
gateway are then unnecessary. BLE remains the only BGM application connection.
Closing the application does not require re-registering the CAN module.

| Responsibility | Component |
| --- | --- |
| Qt GUI, joystick circle boundary, hotkeys, dialogs | Shared BGM application |
| BLE pairing, authentication and session numbers | Application and rnetbridge |
| R-net registration and identity verification | rnetbridge |
| Control takeover/return and CAN confirmations | rnetbridge |
| Cyclic inputs, neutral barrier and watchdogs | rnetbridge |
| Battery, measured speed, distance, seating selection | rnetbridge decodes CAN and publishes BLE status/metadata |
| Forwarding all CAN frames over Wi-Fi | Temporary nadhh gateway |

## Programs and source

- Linux: `build/RELEASE/qt_attendant` (or `bgm_remote`).
- Android: `android_bgm_remote/build-qt.sh`, target `bgm_remote`.
- Both: `qt_bgm_remote/main.cpp`, `remote_client.*`, `remote_ui_controller.*`
  and shared widgets from `qt_attendant/bgm_ui.cmake`.
- Firmware: `rnetbridge/core/bgm.*`, `control.*`, `registration.*`, `seating.*`.
- Transport: `rnetbridge/core/can_transport.hpp`, implementations in
  `rnetbridge/main/can_transport.cpp`.

`qt_attendant_can_legacy` is the old direct-CAN tool for regression tests and
diagnostics only. It is not installed and is not the BGM launcher. Do not start
it on can0 while the gateway runs.

The application accepts only rnetbridge's BLE service and backend marker.
There is no fallback to a Linux BLE server or direct CAN access. `--ble` remains
a no-op compatibility option for existing autostart entries; BGM is always a BLE client.

## Interruptions

Connecting never requests control. Takeover requires an explicit user action,
verified registration and fresh controller frames. Confirmed ownership requires
a fresh neutral input before displacement can be applied. BLE disconnect, input
inactivity over 250 ms, pause or application background ends input permission.
rnetbridge requests return while CAN is available; a delayed takeover confirmation
also triggers return. Reconnecting never replays previous movement.

CAN confirmations have their own timeout. CAN transport loss invalidates control
and inputs. The direct driver stops on transmit/bus faults rather than replaying
queued old frames; currently a module restart is required afterwards. Direct
CAN hardware testing remains pending.

## Configuration and final installation

Firmware builds use the private registration profile and optionally
`rnetbridge/private/ui-config.json`. This file contains matching configuration
previously read from the wheelchair: names, seating assignments, softkeys and
battery warnings. This is stored configuration; a complete automatic configuration
reread has not yet been ported to ESP32. Seating movement remains disabled without
confirmed assignments.

Select **Direct Waveshare CAN_1** in `idf.py menuconfig` for the final installation.
Then **Enable Wi-Fi status and gateway connectivity** can be disabled. BLE apps
and the control core are unchanged. CAN_1 uses GPIO15 TX, GPIO16 RX and 125 kbit/s.
CAN_2 is not implemented.

## Read-only connection check

```bash
QT_QPA_PLATFORM=offscreen build/RELEASE/qt_attendant --probe
```

The check discovers/pairs rnetbridge, authenticates the service and reads status
and display metadata. It never requests control or sends driving/seating inputs.
The default key file is `~/.config/LocalRNet/qt_attendant/ble-key`; override with
`--key-file FILE`. Use the passkey from the rnetbridge USB console for first pairing.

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

The optional UDP variant is documented separately: [DTLS/UDP](../rnetbridge/UDP.md).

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

## Linux diagnostics

For unexpected return to JSM, log BLE state changes, operator actions and the
specific disconnection reason in a terminal:

```bash
QT_LOGGING_RULES='dfreernet.bgm.ble.debug=true' qt_attendant
```

Output excludes keys and signed command data. A simultaneous passive CAN capture
can distinguish a BGM return request from a JSM transition. Read-only `--probe`
never requests control takeover.
