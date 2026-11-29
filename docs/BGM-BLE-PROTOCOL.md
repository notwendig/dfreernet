# BGM BLE protocol, version 1

The Linux peripheral is `qt_attendant`; the independent Android central is `android_bgm_remote`. `qt_bgm_remote` is an optional Qt Linux development central. This protocol transports typed controls, not arbitrary CAN frames or configuration files. Both sides implement fixed cross-language vectors in their offline tests.

All multibyte integers are little-endian. Every GATT value is at most 20 bytes, so no enlarged ATT MTU is required. Service UUID: `32189cc0-67e2-4e1b-b743-13f88ba83000`. Characteristic UUIDs share its prefix, with the following final four digits:

| Suffix | Value | Properties | Length |
| --- | --- | --- | --- |
| `3001` | Fresh connection challenge | Read | 16 |
| `3002` | Client proof written / server proof read | Read, Write | 16 |
| `3003` | Signed command | Write, Write without response | 18–20 |
| `3004` | Status | Read, Notify | 20 |
| `3005` | Fragmented display metadata | Read, Notify | 0–20 |

All except the public challenge require **encrypted, authenticated Bluetooth pairing**; notification CCC subscription writes require the same security. A Linux pairing agent capable of numeric comparison/passkey must be available. The Android client requests OS bonding before GATT setup, then serializes descriptor writes and characteristic operations. BLE pairing and the application secret are separate checks. Advertising uses the short name `RNet-BGM` and the service UUID.

## Authentication

The application key is 16 random bytes, represented locally as exactly 32 hexadecimal characters. Linux creates a private mode-0600 key file on explicit BLE startup or `--ble-print-key`; Android stores the entered key in private preferences with backup disabled. Keys are neither logged nor bundled. Each BLE connection gets a fresh random 16-byte challenge. Proofs use HMAC-SHA256, truncated to the first 16 bytes:

- Client proof: `HMAC(key, ASCII("dfreernet.bgmble.v1") || challenge)`.
- Server proof: `HMAC(key, ASCII("dfreernet.bgmble.server.v1") || challenge)`.

Authentication must complete within 60 seconds. Android allows up to 60 seconds for GATT setup and encrypted subscription/pairing operations so a human can enter the OS passkey; the short 250-ms operation/input checks apply after verification. Three bad proofs/MACs lock the session and disconnect it. The Linux bridge handles both the Qt `connected()` signal and `ConnectedState` because the BlueZ DBus peripheral backend may report only the state transition; duplicate notifications preserve the same challenge/session. The central verifies the server proof before enabling controls; it retries a not-yet-published proof a bounded number of times. Reconnection always creates a new challenge, sequence and authentication state. It never resumes movement or automatically takes control.

## Commands

| Offset | Field |
| --- | --- |
| 0 | Operation, uint8 |
| 1 | Strictly increasing nonzero sequence, uint32 |
| 5 | Last received server tick, low 24 bits (milliseconds) |
| 8 | Last received generation, low 16 bits |
| 10 | Optional operation argument(s) |
| end − 8 | Command HMAC, 8 bytes |

The HMAC is the first 8 bytes of `HMAC-SHA256(key, ASCII("dfreernet.bgmble.command.v1") || challenge || preceding payload)`. Linux rejects unsigned, malformed, repeated/out-of-order, future-dated or more than 200-ms-old commands, and commands from a different generation. Tick age uses modulo-24-bit arithmetic. Sequence cannot wrap within a session. Unknown operations and extra bytes are rejected.

| Operation | Number | Arguments |
| --- | --- | --- |
| Take control | 1 | None |
| Return control | 2 | None |
| Next mode | 3 | None |
| Next speed step | 4 | None |
| Set speed | 5 | uint8, 0–100 |
| Pause | 6 | None |
| Resume | 7 | None |
| Axes / remote input heartbeat | 8 | signed int8 X, signed int8 Y |
| Request display metadata | 9 | None |

Axes each range from −100 to +100, with squared vector length at most 10201 to allow integer rounding of the circular joystick. Speed uses the existing BGM speed setting and does not scale joystick range. Mode/speed actions neutralize input first. Take/return and configuration readiness still pass through the existing Linux state machines and CAN confirmation gates. Receiving a valid command acknowledges protocol acceptance, not controller completion.

## Status

| Offset | Field |
| --- | --- |
| 0 | Version = 1 |
| 1 | Flags (table below) |
| 2 | Mode, 1=drive / 2=seating |
| 3 | Speed setting, 0–100 |
| 4, 5 | Actual BGM output X/Y, signed int8 |
| 6 | Confirmed seat axis: 0=unknown or `20`–`2f` hex |
| 7 | Seat-selection feedback revision, low 8 bits |
| 8 | Server monotonic tick, uint32 milliseconds |
| 12 | Control generation, uint32 |
| 16 | Last accepted command sequence, uint32 |

| Flag | Meaning |
| --- | --- |
| 1 | System powered |
| 2 | Registration/configuration permits controls |
| 4 | BGM currently owns control |
| 8 | Existing held-input gate satisfied |
| 16 | Control suspended |
| 32 | Remote input lease active, including pending takeover/return |
| 64 | This BLE session authenticated |
| 128 | Resume permitted by the existing return-confirmation gate |

The generation changes on power, mode, suspension and remote-lease transitions. Both clients neutralize held input on a new generation. Profile 8 is the fixed BGM profile; its configured name arrives in metadata. A local owner does not grant a remote input lease. The Linux window's return/pause remains available, and local joystick heartbeats cannot overwrite an active remote lease.

## Display metadata

Compact UTF-8 JSON includes the `axis_displays` object described below and five string fields: `profile`, `mode`, `axis`, `status`, `detail`. Linux bounds the three names to 80 Unicode characters, status to 160 and detail to 300. A 4-byte fragment header contains a uint16 message ID, uint8 zero-based index and uint8 total count, followed by up to 16 payload bytes. Nonfinal fragments must have 16 payload bytes. At most 255 fragments / 4080 bytes are accepted, strictly ordered with a matching ID/count and a three-second assembly deadline. A new index-zero fragment replaces incomplete data. Clients may explicitly request metadata; retry intervals are at least four seconds to avoid repeatedly restarting a valid transfer.

Seat selection uses the actual wire axis code and feedback revision. Previous/Next generates bounded X-only pulses, waits for fresh feedback and uses opposite-direction traversal when a confirmed endpoint repeats. It does not assume every possible axis is enabled. Up/Down requires a known selected axis and stays neutral during selection. No seat position is inferred from these frames.

## Freshness and return

Status is emitted every 50 ms. While a remote lease exists, Android sends current axes/neutral every 50 ms and never queues old movement behind a busy GATT write. Android disconnects on status age over 250 ms, UI input heartbeat age over 150 ms, or blocked control writes. Linux independently expires remote input after 250 ms without an accepted axes heartbeat, neutralizes, suspends and requests confirmed control return. A disconnect uses the same path. An outstanding late takeover confirmation is immediately answered with a return request. Pause can be released only after the existing return gate allows resume. Normal explicit Return relinquishes the lease after confirmation without leaving the BGM paused.

These are application checks, not a certified safety channel or independent hardware watchdog. Radio pairing/timing and end-to-end physical behavior require separate hardware validation. The standard tests never use live CAN.

### Configured seating graphics

Names metadata includes legacy `axis_displays` (decimal selector keys 32–47, normalized integer picture masks 0–63). For ICS, it is empty: `seating_family` is `ics`, `axis_enabled` supplies boolean availability from the actual configuration, and `axis_picture` supplies the picture decoded from the current completed display transaction. `axis_picture_code` and `axis_picture_revision` bind that picture to its selector/status revision. Clients must keep the diagram gray until these match the current status; stale metadata must never paint a new selection. Missing/unrecognized pictures block movement. No fixed per-device function list or picture-by-function table is used for ICS. Other families retain their own channel/Axis Enabled filters.

## Interoperability vectors

Key `00112233445566778899aabbccddeeff`, challenge `000102030405060708090a0b0c0d0e0f`:

- Client proof: `105e4980b1b7a26a880a04b2ad91e4c1`.
- Server proof: `1bd3c010a129b359f87e35236d6a6e84`.
- Status: `01ef0214b9472ffeefcdab004523010078563412`.
- Signed Axes command, sequence `12345678` hex, tick `abcdef` hex, generation `12345` hex, X −71 / Y +71: `0878563412efcdab4523b947f622656fe4a7d815`.

Source references: [Android BLE transfer](https://developer.android.com/develop/connectivity/bluetooth/ble/transfer-ble-data), [Android Bluetooth permissions](https://developer.android.com/develop/connectivity/bluetooth/bt-permissions), [Qt peripheral controller](https://doc.qt.io/qt-6/qlowenergycontroller.html), [Qt service signals](https://doc.qt.io/qt-6/qlowenergyservice.html), [Qt ATT security constraints](https://doc.qt.io/qt-6/qbluetooth.html#AttAccessConstraint-enum).
