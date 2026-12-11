# Development

[English](DEVELOPMENT.md) | [Deutsch](DEVELOPMENT.de.md)

## Build and run

The supported development frontend is native Linux, C++17, CMake 3.21+, Ninja, Python 3, zlib development files and Qt 6.10+ (Widgets, Sql, DBus, Bluetooth, 3DCore, 3DRender, 3DExtras, LinguistTools; Test for tests). No additional network services are required at runtime. Qt 6.11.2 is installed on the current development host. The shared desktop chair renderer requires Qt 3D (`qt6-qt3d-devel` on Fedora), including in headless builds.

```bash
scripts/build.sh
scripts/test.sh
scripts/run.sh --language en_US
```

CMake target and binaries: `dfreernet`, `build/RELEASE/dfreernet` and `build/DEBUG/dfreernet`. `scripts/build.sh` defaults to RELEASE (`RelWithDebInfo`); `scripts/build.sh DEBUG` uses CMake `Debug`. Set `DFREERNET_BUILD_MODE=DEBUG` for launch, test, package, and Python integration scripts. Scripts use two build jobs. Compiler warnings are enabled for native source targets. For manual CMake use, provide the same Qt modules and use an out-of-source build.

In VSCodium, reload the window and select the **DEBUG** or **RELEASE** configure preset in the CMake Tools project status panel. Its Build, Test, Debug and Launch controls then use the corresponding `build/` directory.

Native runtime resources are embedded from checked project files in `resources/`. CMake runs `scripts/embed_resources.py`, which checks their pinned SHA256 values and creates a C++ translation unit. The main program requires explicit acceptance of its startup warning before constructing the document/controller UI. `--quit-after` can reject this warning for UI checks; it cannot accept it.

## Source map

| Location | Responsibility |
| --- | --- |
| `src/qt/` | Widgets, translations, settings, typed editors, icons, startup notice, passive heartbeat |
| `src/document.*`, `src/database.*`, `src/values.*` | File preservation, catalog layout, typed value mapping |
| `src/can_reader.*`, `src/can_writer.*`, `src/can_socket.*` | Bounded controller transport and read/write state machines |
| `src/program_controller.cpp` | Controller-write helper used by the Qt application |
| `tests/` | Offline tests, SocketCAN test programs and private fixtures |
| `scripts/` | Build, launch, packaging, virtual CAN checks and fixture/catalog generation |
| `translations/rnet_de_DE.ts` | German Qt Linguist catalog; English source language |

Internal `rnet_*` library/helper names, the `RNet` Qt translation context, `.R-net` document extension and historical evidence filenames are retained for compatibility. They are not the displayed product name.

## SQLite catalog

`supports_direct_edit` enables every writable mapped integer field of width 1/2/4 with matching catalog storage width, independently of its original UI editor. Custom, bitmask and nullable fields use the raw-integer editor; mapped kind-3/4 value tables use their explicit choices, including scaled parameters. An unusable discrete map is never bypassed. Display conversions are not applied to raw input. Read-only access codes, unknown file versions and opaque text types remain restricted; text editor 17 keeps Windows-1252 validation. `encode_parameter_value` enforces raw bounds, steps, signedness and storage range; `edit_value` enforces the selected access level and updates group checksums. Fixture-free Qt tests audit every value in the bundled default document, compare the UI edit gate at Dealer/Factory levels, round-trip custom and bitmask fields, reject invalid maps and replay affected-file write plans.

`resources/dfreernet.sqlite3` is the pinned, versioned data source. It contains structured tables for parameters, parameter texts/fields, storage maps/groups/sections/items, editors/options, filenames, menus and resource texts. Opaque template/reference data remain in explicitly named BLOBs. Unsigned 64-bit storage keys are preserved as decimal text.

The build verifies the checksum and SQLite integrity, then compresses and embeds the database. Runtime opens a private temporary copy read-only through QtSql/QSQLITE and loads the catalog directly from the tables. The local application directory also includes an inspectable copy under `share/dfreernet/`. Editing that copy does not replace the embedded runtime catalog.

RND imports create new database files using a transaction and readback checks; existing files are rejected. Imported catalogs are not automatically activated for controller access. Developer table-export/database-generation tools are `scripts/export_catalog_tables.cpp` and `scripts/build_catalog_sqlite.py`; ordinary builds do not import an RND file.

## Preferences and translation

Application identity: `LocalRNet` / `dfreernet`, version 1.5.2. Qt QSettings stores preferences in the platform-native location (normally `$XDG_CONFIG_HOME/LocalRNet/dfreernet.conf` on Linux). On first use of the new name, existing `LocalRNet` / `R-net Qt` keys are copied only if the new store is empty. The old store is left intact. Other persisted paths remain intact; default application-local paths use the new application name.

English (US) is the source language; German uses a compiled Qt `.qm` resource. Add translated strings with the existing `RNet` context, preserve placeholders, update the `.ts` catalog and run translation tests. Qt standard widgets use the installed Qt German translations.

The title bar contains `dfreernet <version>` or `filename — dfreernet <version>`. The Qt application display name is short to avoid a second expanded product title being appended by the platform. The subtitle remains in documentation and the About dialog.

## Verification

GitHub Actions runs the fixture-free `scripts/test.sh` suite for both RELEASE and DEBUG in a Fedora 44 container. The job uses an offscreen Qt platform and does not access physical CAN hardware. Local private-fixture and virtual-CAN tests remain separate.

```bash
scripts/test.sh
# Shared heartbeat decoder check (offline):
QT_QPA_PLATFORM=offscreen build/RELEASE/rnet_preferences_test heartbeatConsumesSharedFrames
```

Do not point integration tests at a live CAN interface. Standard checks run offline. Release 1.5.2 registers 32 offline test targets without optional fixture-dependent targets. Additional cases are enabled when private fixtures are available. Visual changes should include Qt screenshots; tests already capture settings and startup layouts into `analysis/`. Physical access requires a stationary wheelchair and an explicitly authorized operation. Never infer a write authorization from a code change request.

## Local artifacts and recovery

Run `scripts/package.sh` to create `dist/dfreernet/bin` with the application and all required controller helpers, plus bilingual documentation. This directory is relocatable on Linux hosts with compatible Qt 6 including its QSQLITE driver, and zlib installed. It does not bundle those system libraries.

Build trees, Python caches, captures and checkpoint archives are generated/private and ignored. Keep source, fixtures and documentation separate from runtime captures. Do not delete original programmer resources or user configuration files during cleanup.

The local-only files `QUELLSTAND.sha256`, `LETZTE_SICHERUNG.txt` and `CHECKPOINT.json` record development checksums and recoverable checkpoints. They are excluded from Git together with captures, personal configurations and build outputs. Earlier local evidence remains available to the original developer.

Independently authored code is GPL-3.0-only within the scope stated in `SCOPE.md`. The standalone directory contains excluded derived catalog, text and template resources; see `resources/PROVENANCE.md` for origin and redistribution limits. The code license does not clear distribution of the complete bundled application.

## Sleep inhibition and heartbeat recovery

`SleepInhibitor` uses asynchronous QtDBus calls: a logind file descriptor for `sleep:idle` (fallback `sleep`) and a desktop inhibition cookie. Disabling/exiting releases handles; late replies after cancellation or owner destruction are cleaned up as well. Only the main window holds these locks; controller helpers do not. Tests use a private D-Bus and fake services to verify acquisition, release and late replies. Ordinary UI tests disable real sleep inhibitors.

The Qt process binds one SocketCAN raw socket. The window receives frames through it and forwards them to the heartbeat indicator, clock, distance dialog, live dump, and bounded monitor. A `CanSendQueue` thread waits for queued frames and writes them through that same socket. A mutex serializes reads, writes, interface checks, and detach before close. The window rebinds after interface loss or USB re-enumeration; the heartbeat indicator never opens a socket or transmits. The offline regression checks complete heartbeat frames, loss of the shared socket, and recovery. Controller helper executables run as separate processes and retain their own transport and interface lease.

The original programmer's distance-clear messages are extended CAN IDs `0x18300F05` (trip) and `0x18300F06` (total), both with **DLC 0**. In its `CCANMsg` structure, the payload length is at offset `+0x14`; the value `4` at `+0x18` is a message type. An earlier implementation sent DLC 4 and was followed by a reported PM system trip `8104` (unexpected receive DLC). The offline dialog test asserts both zero-length frames. Do not test a reset on physical hardware without explicit authorization and a stationary wheelchair.

Primary references: [systemd Inhibitor Locks](https://systemd.io/INHIBITOR_LOCKS/), [Idle Inhibition Service](https://specifications.freedesktop.org/idle-inhibit/0.1/index.html).

## Optional Wine programmer subproject

[`wine/README.md`](../wine/README.md) describes the separate PE32 `ftd2xx.dll`,
local USB-command processing and native UDP/SocketCAN proxy. Build with
`wine/build.sh`; `python3 wine/tests/offline.py` exercises the DLL under Wine
without opening CAN. `wine/run.sh --prepare-only` stages a private copy of the
installed OEM Programmer. Actual `wine/run.sh` operation forwards Programmer
CAN requests to `can0` and requires explicitly authorized stationary hardware
use. The native dfreernet application does not depend on this DLL.

## Linux attendant subproject

Post-commit readback retains the 30-second readiness deadline. A different client can acquire the repository between a zero status response and our initial ownership request; the local trace shows `CF80/0x26` in that position. `RepositoryAcquireRejected` distinguishes this initial refusal from a later ODI-80 release error. Only this known initial refusal permits another status-wait/read attempt; download, metadata and commit are never repeated. An explicitly rejected acquire sends no cleanup release. Unknown rejection codes, later read errors and mismatches remain unverified failures. Fake-peer tests reproduce interleaved client-1 traffic, temporary foreign ownership and eventual matching readback on both supported nodes, checking exactly one allocation/commit and zero foreign releases.

Controller-write target selection uses `find_repository_target`: read status and complete affected baseline files on supported nodes 2 and 3, and require exactly one byte-for-byte/version match. Initial silence or the observed ODI-80 rejection `0x20` skips that candidate; busy state, unknown rejections, transfer errors and ambiguous matches abort. No download occurs during discovery. The chosen node is recorded in `target-node.txt` and `TARGET_VERIFIED`, passed to the file-bounded write capability and writer, and checked again through the existing comparison under ownership. The UI requires matching target/release/completion node and file count. Address flexibility does not establish compatibility with arbitrary modules or firmware; no failed write is retried automatically. The legacy PID68 helper still uses node 2.

`ConfigurationRead` starts a fresh native configuration read only after confirmed BGM readiness or registered reconnect. `rnet_config_read --stdio OUTPUTDIR read` opens no CAN socket or interface lease: the child emits `TX ID#HEX` and receives `RX ID#HEX` over pipes. Both transports share `repository_read_policy.hpp`; the BGM parent checks each request again and uses its existing sender. Parameter downloads, power and joystick commands cannot pass this policy. Controls stay disabled until successful completion and verified repository release. Normal close permits bounded release-only cleanup; power-down, interface loss and a new boot discard pending requests immediately. Read failure does not retry within the same startup epoch.

`configuration_labels.cpp` extracts catalog `MODE_NAME` (group 0, zero-based element), `PROFILE_NAME` (group 1, zero-based profile) and `AXIS_NAME` (group 0, element mapped to selector `0x20 + element`). Node 2 is preferred; ambiguous other sources fail. Configured wording is preserved apart from whitespace normalization, with translated fallbacks for missing labels. `ConfiguredNames` validates maps atomically; profile/mode labels are elided with full escaped tooltips. Names never determine protocol IDs or inferred physical geometry. Private snapshots and the names cache live below Qt AppLocalDataLocation, keyed by the complete enrollment-profile SHA256. Cached names do not unlock control; every startup epoch requires a fresh read. The root build/package places the helper alongside BGM; standalone builds require it separately. Local extraction without CAN is available through `rnet_config_read --labels INPUT.R-net OUTPUT.json` (new output file only).

The Linux CJSM2-style panel keeps the Designer layout and adds `CjsmSoftkey` for exclusive release/hold gestures. The helper exports optional `softkeys` metadata: zero-based mode keys with four `{short,long}` pairs, `hold_ms`, four boolean `disabled` flags, `speed_step` and catalog `function_names`. Sources are `SHORTCUT_KEY_[1-4]_(TIMED_)FUNCTION`, `SHORTCUT_KEY_TIMED_FUNCTION_TIME` (raw ×100 ms), `DISABLE_SHORTCUT_[1-4]_KEY` and `SPEED_STEP_SIZE`. `ConfiguredNames` validates this extension atomically; old metadata remains accepted. Gesture cancellation covers focus, hide, disable, changed bindings and mode changes even when the new mode has identical codes. BGM mode/profile/ownership policy is unchanged. Supported accessories use `CanControl::accessory` under confirmed profile-8 ownership: Lights `0C000404#`, Left `0C000401#`, Right `0C000402#`, Hazards `0C000403#`, following can2RNET's `JoyLocal_V2.py`. These toggles are requests, not confirmed light telemetry. Unsupported function codes never reach an unrestricted CAN sender. Dedicated MODE and speed controls do not reinterpret the global physical-button table. The local Settings function is an assignment inspector, not an editor of CJSM2 hardware settings.

The optional `ATTENDANT_SEATING_PDF` build target imports four verified page-2 reference images into `attendant-seating-artwork`; the source PDF is not embedded. The Linux window opts into `SeatView::loadReferenceArtwork`. Gray parts provide alpha stencils, selected template pixels provide their highlights, and the scene excludes printed telemetry and captions. Reference sprite roles retain the same normalized mask bits as the vector fallback. Rendering never changes function eligibility or CAN messages.

Offline targets `configuration_display_names`, `configuration_stdio_transport` and `attendant_configuration_names` cover index mapping, malformed/conflicting names, strict read policy, pipe replies, matching-profile cache, startup gating and cancellation. Widget checks use synthetic names and generate a distributable screenshot. Existing local configuration snapshots may be inspected read-only; never add their names or backups to Git.

The Linux [`qt_attendant`](../qt_attendant/README.md) subproject starts live control on `can0` without options using a validated private profile. Its `run.sh` launcher configures both `can0` and `can1` at 125000 bit/s (override: `RNET_BITRATE`) before live startup; already correct UP adapters are left unchanged. Required changes respect the shared interface lease. Only permission-denied `ip link set` calls are retried using `sudo -n`, keeping the GUI unprivileged. Setup failure prevents application launch; completed setup steps are not rolled back. Offline/observe/playback/help/UI-check launches skip this setup. The setup tests simulate commands and never open real CAN. Direct binary launches require preconfigured interfaces.

Pure state machines separate registered startup, system-requested enrollment, table transfer, POP reads, readiness, ownership, mode changes and return. Only confirmed ownership enables joystick/speed output. Joystick travel is ±100 independently of speed (0..100). UI input is refreshed every 50 ms and expires after 250 ms without refresh; the 10-ms CAN timer cannot refresh stale input. Focus changes preserve protocol state, ownership, mode and speed, while immediately centering the joystick. The Widgets UI timer emits neutral heartbeats in the background; returning to the window requires a new pointer gesture. Background UI failure still expires the input watchdog. Power-down latches until `00C`; interface checks/reconnects never restore an old ownership request. Close, SIGTERM and SIGINT request bounded return before Qt exits. One live app per interface and the shared controller-helper lease prevent competing senders. `--offline` opens no CAN socket; automated startup checks use offline mode or an invalid interface. Private capture tests skip when fixtures are missing. The latest default-start/shutdown hardening has offline coverage but still needs a fresh live validation. Build with `-DDFREERNET_BUILD_ATTENDANT=OFF` to omit it and its Widgets frontend.

The attendant tray uses Qt Widgets (`QApplication`, `QSystemTrayIcon`, `QMenu`) with the Designer-based Widgets window. Tray preferences use `tray/startHidden` and `tray/minimize` in the app QSettings. Diagnostics ignore saved tray preferences. `--no-tray` provides visible recovery. Hiding is independent of control suspension; an explicit suspension preserves the module transport, returns ownership and blocks input. A late takeover confirmation during suspension is immediately returned; resume waits for return and never takes control automatically. The additional `attendant_system_tray` target uses simulated tray availability and offscreen windows. Hidden-window Widgets checks verify neutral input remains fresh, and menu checks cover settings, fallback and exit.

`RegisteredResume` handles a fresh app process on an already running bus when a private `resume_reference` is present. It requires repeated matching driver identity/heartbeat traffic, reads C8/C9 from all four expected peer slots, runs the captured seven-step slot-0 POP read session and compares both variable values plus ODI 0x40/0x50 to the reference. Only matching replies enable the existing manual takeover path. It emits no enumeration, table transfer, readiness reset, profile-selection or joystick frames. Read-session cleanup is bounded and keeps other clients' explicit rejections intact. The new `attendant_registered_resume` offline target exercises acceptance, wrong identities/client addresses, changed configuration, conflicts, timeout and cancellation; `attendant_capture_decoder` also checks reference extraction. `tools/resume_reference.py` derives the optional private fields from a complete original startup and retains a backup. The user has confirmed reconnect, registration/deregistration and control on the local system; broader hardware and fault-injection validation remains separate.

## Native IR editor

[`qt_iredit`](../qt_iredit/README.md) edits local RnIR3 menus and Pronto Hex without Wine or CAN. The bounded native NRBF parser preserves menu structure and both signal slots; physical signal conversion remains experimental. The main build includes its offline parser and Qt Widgets checks.

The BGM frontend is now Qt Widgets. Edit `qt_attendant/attendant_window.ui` and `playback_window.ui` with Qt Designer; `JoystickView` is a promoted QGraphicsView with a QGraphicsScene. Its GUI-thread 50-ms timer updates held input or background neutral; the controller watchdog remains independent. The main window handles focus/hide/close events, and the tray filters ordinary close/minimize events before the existing return-before-exit path. Offline playback uses Widgets and never creates a CAN controller. The `attendant_widgets_ui` target replaces the QML checks and covers mouse/touch release and cancellation, full-range/radial axes, focus, suspension, hidden ownership, keyboard actions, translation and playback. Qt Quick, Quick Controls 2 and QuickTest are no longer build dependencies.

The BGM settings dialog is also a Designer form (`preferences_dialog.ui`). Local display/hotkey settings use `bgm/ui` and debounced `saveGeometry`/`restoreGeometry` uses `bgm/windowGeometry` in the same QSettings as tray preferences. The main-window event filter handles configurable single-combination hotkeys, ignores autorepeat and other windows/dialogs, and shares the existing short/hold softkey path. Focus loss and rebinding cancel gestures; Escape neutralizes held widgets as well as controller axes. Widget and tray tests use isolated temporary settings.

Seating mode (confirmed mode 2) replaces the joystick with `seat_panel.ui`, a promoted `SeatPanel` and the original `SeatView` QGraphicsScene drawing. The primary takeover/profile/speed controls stay in place. Only the active mode's UI input source reaches `setAxes`; inactive sources cannot overwrite a held seating button with neutral. Previous/Next use bounded 250-ms X pulses; Up/Down refresh ±100 Y while held and cancel on release, focus/hide, disable, pause and mode changes. `SeatingSelection` passively recognizes complete `0C180400#0202` / `0C180401` / `0201` display transactions with a one-second bound. Known local selector codes 20/21/22/23/2D/2E/2F map to lift/backrest/tilt/legrest/leg length/left footplate/right footplate. They are not measured positions. Unknown, incomplete or conflicting selection stays gray; movement buttons require a known axis. The UI never advances the live highlight from its own command. Offline simulation cycles all 16 function codes locally. The read-only decoder does not register, query or write to a controller.

`SeatingNavigation` adds wrap for the function sequence confirmed by the chair: a different confirmed code completes an ordinary step; the same confirmed selection identifies a clamped endpoint and starts opposite-direction steps to the confirmed opposite endpoint. Each step uses 250 ms X displacement and at least 100 ms neutral; Y is always zero. Bounds are one second per reply, 20 seconds total and 16 different functions. Timeout, conflicting feedback, a detected cycle, focus loss or cancellation stop at neutral. A timeout never proves an endpoint. A revision counter distinguishes new complete display transactions from repeated UI updates. All codes 20–2F are accepted; for nine unnamed codes the chair parts remain gray and a yellow number identifies the selection. Disabled controller functions are never enabled.

## BGM BLE and standalone Android

`qt_attendant/ble_protocol.*` and `ble_bridge.*` implement the radio-independent protocol and input-lease handling; `ble_server.*` supplies the optional Qt Bluetooth peripheral. `qt_bgm_remote/` is a Linux Qt development client. The native Android client is a standalone Gradle root, `android_bgm_remote/`, excluded from CMake. Open that directory directly in Android Studio and run `./gradlew testDebugUnitTest lintDebug assembleDebug` there. The Linux build additionally requires Qt Bluetooth (`qt6-qtconnectivity-devel` on Fedora). See [Android setup](../android_bgm_remote/README.md) and [protocol](BGM-BLE-PROTOCOL.md). CTest covers protocol/bridge and desktop demo controls without opening a radio or live CAN interface.

## CJSM2 EEPROM analysis

[EEPROM reading and decoding](EEPROM.md) records the separately verified raw-memory protocol, the 4-KiB field map, BGM enrollment correlations and the rejected ROM request. These observations do not add a generic memory-dump feature to the GUI. Device-specific dumps, wire logs, decoder artifacts and the complete bilingual case record remain under ignored `analysis/cjsm2/`; decoding them is offline. Physical reads are separate explicitly authorized operations, not integration tests.
