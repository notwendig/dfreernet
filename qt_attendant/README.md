# R-Net Control for Linux

The active Linux BGM is now a BLE-only rnetbridge client built from the same source as Android. [Current architecture and usage](../docs/BGM-ARCHITECTURE.md).

## Previous CAN implementation: diagnostics and regression tests only

The technical reference below applies to `qt_attendant_can_legacy`, not the active BGM.


[English](README.md) | [Deutsch](README.de.md)

Part of dfreernet 2.0.2. The window, tray and launcher use **R-Net Control** (German: **R-Net Steuerung**) with a shared blue joystick icon.

Qt 6 / C++17 application for the captured and tested R-net configuration: attendant slot 0, passenger slot 1, PM slot 3 and attendant profile 8. Mode 1 is driving; mode 2 is seating. A private profile supplies device identities, expected peers and startup tables.


The interface uses **Qt Widgets and Qt Designer**. Open [attendant_window.ui](attendant_window.ui) in Designer to edit the window layout and [playback_window.ui](playback_window.ui) for offline playback. The promoted `attendant::JoystickView` is implemented with `QGraphicsView`/`QGraphicsScene` in `joystick_view.cpp`. Mouse/touch input, UI heartbeat, focus-neutral behavior and tray lifecycle retain the existing controller. Qt Quick/QML is no longer required.

## CJSM2-style controls

The Linux BGM uses a dark central display with four blue side softkeys: **1/2 on the left**, **3/4 on the right**. The upper symbol is the short function, the smaller lower symbol the hold function. Release before the configured threshold to request the short function; holding requests the second function once and suppresses the short function. Repeated status updates do not restart a hold. Focus loss, hiding, disabled controls, mode changes and changed bindings cancel the gesture.

The fresh startup read supplies the current mode's four short/hold bindings, hold threshold, disabled-key flags and speed step. The shipped local configuration uses 1.5 seconds; this is read from the document, not fixed in the UI. Missing bindings stay unassigned. Demo bindings are used only by the explicit offline simulator. **MODE** retains the confirmed Drive/Seating exchange, with profile 8 unchanged. The **orange-red turtle** lowers the speed limit and the **green hare** raises it, within 0–100%; the center speed button retains its existing cycle. The joystick range remains ±100 and is not scaled by that limit. Seating retains the actual configured selection, yellow primitives, arrow buttons and cursor keys.

Supported softkey functions are lighting/left indicator/right indicator/hazards, mode up/down or direct mode 1/2, and speed up/down. Lighting buttons send toggle requests only under confirmed BGM ownership; the UI does not claim a confirmed lamp state. Settings opens the tabbed local preferences menu; the Softkeys tab shows controller assignments read-only. Other configured functions, including additional modes, direct/latched actuator commands, horn, IR and Bluetooth actions, retain their names/symbols but are unavailable; holding an unsupported second function never executes the first instead. Softkeys do not introduce a generic raw-function sender; automatic takeover at normal app startup is described below. Global CJSM2 physical-button assignments are not emulated by the dedicated BGM MODE/speed controls.

The layout remains editable in Designer. The default artwork is independently drawn; optional local guide artwork is described below. Reference: [Permobil assignable buttons and softkeys](https://cdn2.hubspot.net/hubfs/7368006/Academy/Content/PDF/Assignable%20buttons%20Quick%20start.pdf).

[Driving](../docs/screens/attendant-gui3d-drive.png) · [Seating](../docs/screens/attendant-gui3d-seat.png) — offline examples with generic names, not a hardware validation.

### Compact layout, menu and hotkeys

Without saved geometry the window starts at **480 × 510 pixels**. Driving and seating share one stacked display area; window size and minimum size remain the same across mode changes. The window remains resizable and its geometry persists. Each pair of side softkeys spans the entire graphics panel height with equally sized buttons. Smaller symbol-only softkeys leave more room for the joystick and chair; tooltips retain the function names. **Menu** or **,** opens a Designer dialog with four tabs:

- **Display:** compact layout, side softkeys and diagnostic counters.
- **Hotkeys:** change or clear individual keys, or restore defaults. Duplicate bindings and reserved navigation keys are rejected.
- **Softkeys:** inspect the current mode's short/hold functions from the controller configuration.
- **Seat labels:** assign local display names to options 1–4. Empty fields restore the controller name or Option X. Names persist locally and never change CAN selection or movement gates. For this observed setup, options 2/3/4 represent leg length/left footplate/right footplate.

Defaults: **F1–F4** for the four softkeys (short/hold), **M** next mode, **F8** take/return control, **+ / −** speed, **S** cycle speed, **F9** pause/resume control, **Esc** neutralize local input. Resuming never takes control automatically. Seat bindings are now configurable too: defaults are ←/→ select and ↑/↓ move while held. All 16 BGM actions appear in the Hotkeys tab. All visible shortcut hints are light blue and bold; only matching characters within words are underlined. If the key occurs in the label, only its first matching occurrence is underlined (M in MODE, S in Speed). Otherwise the shortcut appears to the right on the same line; symbol softkeys place it centered at the bottom below the vertical symbols. No extra Alt shortcuts are created. Former defaults Ctrl+M, Ctrl+S and Ctrl+, migrate to M, S and comma without overwriting conflicting custom bindings. Standard navigation (Tab/Shift+Tab, Space/Enter, Alt+F4, Esc in dialogs) is listed and remains fixed. Legacy eleven-action settings gain seating/speed bindings, migrating the old default mode key F6 to M. Hotkeys work only in the visible, active main BGM window; they are inactive in dialogs and the tray. Losing focus cancels pending key gestures and neutralizes input while preserving ownership.

**Window position and size persist**, including across tray hiding and app restarts. Qt restores geometry onto available screens. Layout and hotkeys use `bgm/ui`, and geometry uses `bgm/windowGeometry` in local Qt settings (normally `~/.config/LocalRNet/qt_attendant.conf`). These preferences do not change controller configuration.

[Display preferences](../docs/screens/attendant-settings-display-de.png) · [Hotkeys](../docs/screens/attendant-settings-hotkeys-de.png) · [Seat hotkeys](../docs/screens/attendant-settings-hotkeys-seating-de.png) · [Seat labels](../docs/screens/attendant-settings-seat-labels-de.png)

Mouse and touch input must start inside the visible joystick circle. Pressing outside stays neutral even when the held pointer is dragged into the circle. Release and start a fresh press inside to operate the joystick. A gesture started inside retains the radial 100% limit while dragging.

The speedometer has a logarithmic 0–13 km/h scale, with more room for low speeds. Trip and Total display fresh distance broadcasts (`0x1C300204` or `0x1C300304`) in kilometres. The speed scale and km/h field use CAN frame `0x140C0301` when the local BGM setting `bgm/canSpeedKmhPerCount` contains a confirmed factor in km/h per raw count. The signed, little-endian 16-bit value is displayed as a magnitude. Without calibration or after one second without a valid speed message, the speed field shows a dash. Missing or stale distance readings appear as a dash.

An orange turtle in the BGM header indicates the suspected speed restriction observed in the legrest captures. The indicator requires the captured pair `0C140400#82` and `14300301#29`. It clears when the status changes, on `14300301#64`, or after three seconds without the matching periodic status.

### Driving with cursor keys

In driving mode, ↑/↓ move forward/backward and ←/→ steer left/right. Each direction starts at 10% joystick travel and ramps evenly to 100% over five seconds while held. Steering and forward/backward input can be combined, with total travel bounded radially at 100%. The configured driving speed remains unchanged. Releasing a key immediately stops that direction; a fresh press starts slowly again. Opposite keys neutralize input until all direction keys are released. Escape, focus loss, hiding and mode changes also neutralize input. The configured seat direction hotkeys control the corresponding driving directions in driving mode; disabled hotkeys, dialogs and editable fields remain excluded.

## Complete interface in Qt 3D

All movement arrows are red and use the lift arrow’s thickness. Lift and leg length are centered. Tilt and footplates use rear-edge 90° arcs. The backrest arc is on the seated person’s left, has radius half the backrest length and uses 0° backward / 90° upward over 0–110°. Narrower braces share one centered clockwise legrest arrow from −90° to 180° (a −90° signed sweep with this angle convention). [All current seat views](../docs/SEATING-3D.md).

The chair now uses the 15 actual solids from the [editable FreeCAD model](../cad/bgm-seat/README.md). The verified `assets/bgm-seat.json` export contains smooth surface meshes, local placements and joint groups from the FCStd file. It is embedded as a Qt resource; FreeCAD is needed only to regenerate the export, not to start the BGM. Selection masks, gray/yellow highlighting, movement arrows and input gates are retained.

[Driving view](../docs/screens/attendant-gui3d-drive.png) · [Seating view](../docs/screens/attendant-gui3d-seat.png)

A slim ten-segment battery bar sits at the top between the side keys in both driving and seating modes. The scale has three red, four yellow and three green segments; segments above the charge level are gray. The percentage remains available in the tooltip and to screen readers. It only reads the periodic PM frame `1C0C0300` (one byte, 0–100%) from the locally verified power module in slot 3. It sends no battery queries and does not infer a charge level from other measurements. After five seconds without valid data, system power-off or link loss, all segments turn gray instead of displaying an old charge level. Offline mode has no battery value unless test feedback is injected.

BGM uses the controller configuration to warn at **Low Battery Flash Level** (parameter 73, counted in lit bars). If **Low Battery Alarm** (1055) is enabled, BGM plays one system beep when the warning starts. The frame and lit segments flash slowly until the charge rises above the threshold or the reading expires.

On the desktop, one Qt 3D scene renders the complete main interface: status displays, softkeys, joystick, seating controls and buttons. The existing widgets supply a transparent GUI texture; the chair renders as a spatial model inside the display cutout. Mouse, keyboard, focus and hold gestures continue through the original controls. Changes and window sizes update automatically; `--screenshot` captures both rendering passes.

`RNET_GUI3D=0` selects the previous widget interface with an embedded 3D chair. `RNET_SEAT3D=0` disables both 3D views by default. `RNET_GUI3D=1` forces the shared scene for explicit rendering checks. Dialogs remain separate windows.

The desktop seating panel embeds a real Qt 3D scene. Backrest, cushion, leg supports and footplates are rounded three-dimensional bodies with one camera, lighting and depth testing. Both footplates share identical geometry, sit side by side and always face forward in parallel. Their hinge is at the rear edge; folding uses the X axis rather than a sideways swivel.

The confirmed picture mask and seat function determine highlighting: legrests select the supports, leg length selects the lower telescoping sections, and individual footplates are highlighted separately. Movement symbols are rendered in the same 3D scene. Geometry illustrates the selected function, not measured positions. Input and CAN gates remain with the existing controller.

The **3DCore, 3DRender and 3DExtras** Qt modules are additionally required. `RNET_SEAT3D=0` selects the vector view; `offscreen` and `minimal` automatically use it for headless UI tests. The standalone `attendant_seat3d_preview` utility renders actual 3D captures without a controller or CAN access.

## Vector reference from the local guide

Set `ATTENDANT_SEATING_PDF` to the local **Assignable buttons Quick start.pdf** to import the chair graphics from page 2, Chart A:

```sh
cmake -S . -B build/RELEASE -DATTENDANT_SEATING_PDF="/path/to/Assignable buttons Quick start.pdf"
scripts/build.sh
```

The importer verifies the reference PDF hash and extracts four original images using Poppler `pdfimages`. Chair components are vectorized into smooth Bezier contours with separate shading layers. Backrest, seat, left/right footrests and direction arrows are exported as individual SVGs and assembled SVG views; the app draws those same paths directly with Qt, without raster chair sprites. Importing also requires `potrace`, Pillow, NumPy, SciPy and fontTools. `ATTENDANT_ARTWORK_PYTHON` selects the Python interpreter used for this step. Generated artwork and its source manifest live under `build/RELEASE/attendant-seating-artwork/`, outside Git; a local install includes that optional directory. These reference images remain third-party material outside the original-code license. Without the optional artwork the independent vector chair remains available. `RNET_SEATING_ARTWORK` can point to an imported directory at runtime.

The Linux BGM composes the source chair's gray and yellow parts according to the confirmed picture mask, including the individual footplates. The footplates form a complete matching pair, both facing forward in parallel and offset along the seat's perspective, with vertical up/down folding arrows below each highlighted plate. Left/right refers to the seated person's perspective. Legrests use the Axis 4 movement symbols; leg length additionally shows the vertical extension arrow from Axis 14. Symbols follow the confirmed seat function, while the received picture mask still controls highlighted body parts and movement eligibility. Printed battery bars, English example labels and memory captions are excluded. The caption uses the actual configured axis name. ICS options without a stored name display neutral **Option 1–4**, not the physical-function names printed in the guide. Availability and motion gating are unchanged. This local setup has the supplied guide enabled; its PDF-derived screenshot remains in the private analysis output. The screenshots in this optional 2D section are historical fallback views; the current 3D views are linked above.

## Start without options

At a normal **app startup the BGM takes control automatically once**, after registration/reconnect is verified and the current configuration has been fully read and released. This also applies when starting in the tray. The takeover request selects the last confirmed BGM mode directly and still requires PM acknowledgement. Mode 1 (driving) or 2 (seating) persists under `control/lastMode` in local Qt settings; without a saved mode the default is driving. Joystick input remains neutral. Return, suspension and failed takeover never cause automatic retries. Registration-only, offline, observe and playback modes do not request automatic takeover.

**The original BGM (attendant module) must be disconnected from the R-net bus before starting the emulator and must remain disconnected throughout emulator operation.** The emulator and original use the same captured module identity and slot; they must not be active on the bus together.

```sh
qt_attendant/run.sh
```

Or, after building:

```sh
build/RELEASE/qt_attendant_can_legacy
```

Open the application **before powering on the wheelchair**. Control on `can0` is the default. `run.sh` configures **can0 and can1 at 125,000 bit/s** and brings both UP before launching the app. Adapters already UP at this bitrate are left unchanged. Direct binary launches require interfaces to be configured beforehand. Follow the [connection and galvanic-isolation guide](../README.md).

Setup requires `ip` (iproute2) and Python 3. When network permissions are missing, the script retries only the required `ip link set` commands through `sudo -n`; the application itself runs as the normal user. If sudo requires a password, run `sudo -v` in the same terminal, then retry `qt_attendant/run.sh`. Both adapters must be present. Missing adapters, a held interface lease or setup errors prevent application startup. Completed setup steps remain in effect if a later step fails. Set `RNET_BITRATE` for another known bus bitrate; the default is `125000`. The application still uses only `can0` by default; `can1` is configured but not used by it.

At power-on, the BGM participates in the common device exchange. An unknown present BGM is registered on explicit system request; according to the user's observation, the system removes a previously registered BGM that is absent at power-on. Keep the emulator running across wheelchair power cycles. **If the BGM is already registered and CAN is running, a newly started app process can verify and reactivate the existing assignment.** This requires the private reconnect reference described below. Profiles without it still wait for common power-on. Hiding and control suspension preserve the module connection. An explicit power-down latches output until the next `00C`. After a CAN disconnect or a control heartbeat timeout, fresh traffic starts verification of the existing registration using the same reconnect reference. Once verification and the new configuration read complete, press **Take control** to resume.

Hint for profiles without a reconnect reference (offline, synthetic interface):

![Power-on](../docs/screens/attendant-power-on-wait-de.png)

The app first sends its normal identity burst. If the system recognizes the registered BGM, normal startup follows. If the system explicitly requests initial enrollment, the app answers after validating the known peer set. It transmits only its own slot-0 table records and requires matching peer responses at each stage. After initial enrollment, it indicates the required restart. Keep the app open for the next power-on; it tries normal startup again. Rejection and timeout do not cause an enrollment retry loop.

Takeover requires confirmed identity, configuration and module readiness. Press **Take control** with the joystick centered. Mode changes and return wait for confirmed suspension before selecting the next mode/profile. On return, the physical passenger device selects its own mode; the app waits for the complete confirmation sequence.

## Configuration and configured names

After confirmed BGM startup or verified reconnect, the app automatically reads a fresh controller configuration before enabling controls. It displays the configured profile, mode and seating-axis names, including names for additional seat functions. Names are shown as configured, independently of the UI language. Missing names use the existing translated labels. The profile button's tooltip includes the complete names and numeric IDs.

The read uses `rnet_config_read` beside the BGM executable, routed through the existing BGM sender and interface lease. The main build/package supplies this helper; a standalone BGM build must also have it alongside. Controls remain disabled until the read completes and repository access has been released. A failed read shows an error without automatically retrying. The next wheelchair power-on starts a fresh read after module readiness. No parameter changes are performed; normal startup subsequently requests its one-shot takeover in the saved mode.

Snapshots and cached names are private, normally under `~/.local/share/LocalRNet/qt_attendant/configuration/<profile-hash>/`. Cached names are accepted only for the matching enrollment profile and never replace the fresh-read requirement. `read-*` directories contain local backups and logs; keep them out of Git. Offline, receive-only and playback modes do not perform this read. Changing displayed names does not expand the supported modes: profile 8 and modes 1/2 still apply.

![Configured names, synthetic offline example](../docs/screens/attendant-configured-names-demo.png)

## Controls

Three buttons accompany the joystick:

- **Take control / Return to passenger:** centered takeover; returning also works while displaced and immediately sends neutral.
- **Profile:** switches the two modes within fixed attendant profile 8. The displayed mode changes only after confirmation.
- **Speed:** cycles through 0, 20, 40, 60, 80 and 100%. The initial setting is 20%.

Joystick travel and speed are independent. Joystick axes reach ±100 in every mode; speed is sent separately via `0A040000`. Radial bounds, the neutral zone and enable checks remain enforced.

![Offline Widgets interface](../docs/screens/attendant-widgets-en.png)

The app stays open when the wheelchair powers down. A new `00C` begins the next startup exchange. X, Alt+F4 and ordinary window closing hide the app in the tray. Fully exit through **Quit** in the tray context menu; this action, Ctrl+C and SIGTERM request confirmed return before exiting. This handshake is bounded; missing confirmation stops output and is logged. An uncatchable process termination cannot execute a CAN exchange.

## Seating mode

In **mode 2**, a seating diagram replaces the joystick. The caption identifies the selection reported by the seat module. Yellow parts follow completed seating-display drawing commands; ICS eligibility comes from the freshly read icon-order table. The diagram does not show measured positions or angles. Driving mode retains the joystick.

- **Previous / Next:** cycle the functions enabled by the wheelchair, wrapping in both directions. An ordinary step is a bounded left/right pulse. If the system clamps selection at an endpoint and confirms the same function again, the app walks in the opposite direction to its confirmed opposite endpoint. Other selection and movement buttons are disabled during this operation. Missing feedback stops at neutral; a timeout is never treated as an endpoint. Selection pulses last 250 ms with a neutral gap and bounded confirmation wait. The local synchronized key/CAN capture showed 150–174 ms pulses without a new selection reply and successful pulses starting around 178 ms; the previous 150 ms minimum depended on the GUI timer phase. Key repeat does not extend the pulse or retry it.
- **Up / Down:** move only while held; releasing immediately sends neutral.
- **Cursor keys:** Left/Right request one Previous/Next step per key press; Up/Down move while held. Key repeat never steps again. Release, focus loss, hide, suspension and mode changes neutralize input; simultaneous opposite/extra arrows stop and require release. Modified arrows and editable connection fields retain their normal behavior.

Operation requires confirmed takeover. Focus loss, hiding, suspension, return and mode changes end the gesture and require a fresh press. Without valid current selection feedback, Up/Down remain disabled; a pending transfer retains the last confirmed picture. Next or Previous can request the next selection update. The app confirms the selection only after receiving the seating-display data block. It selects only functions enabled by the applicable seating configuration; movement additionally requires a recognized complete picture. Previous/Next skip configuration-disabled functions, including at either end when wrapping; all selection pulses keep Y neutral. Up/Down are blocked for unassigned axes, including remote input. No configuration is changed by this filter. Missing or legacy name-only configuration does not enable seating controls. The offline demo has seven explicitly mapped axes.

For **ICS**, eligibility and display order come exclusively from the freshly read **Seating → ICS → Seat Icon Display Order** table (parameters 2020–2035). Zero means Off; nonzero values are order positions, not drawing masks. Available Functions (2016–2019, 2111–2114) additionally excludes None/manual actuators even when they have a nonzero icon-order entry. No fixed list of enabled functions or fixed count is supplied by the app. A present ICS table takes precedence over unrelated ISM/SM/CxSM templates in the same repository.

The helper exports schema 2 with `seating_family`, boolean `axis_enabled` and the original `ics_icon_order`. ICS `axis_displays` stays empty: the app decodes the received drawing primitives inside each complete `0202 … 0201` seating transaction instead of assigning a picture by function number. A function can therefore receive a different picture without a code change. Unknown/incomplete pictures cannot move. Previous/Next skips only configuration-disabled functions; a delayed picture never causes a configured function to be skipped. While a transaction is pending, the last confirmed configured selection stays visible with movement disabled. A newly confirmed function shows its configured name even if its picture is still pending. The twelve selections in the local capture are regression data, not an availability list. The internal normalized picture bits are **1** backrest, **2** tilt arrow, **4** seat, **8** right footrest, **16** left footrest, **32** lift arrow; none is interpreted as a raw ICS order value.

Footplate sides use the seated person’s perspective. On the observed ICS system, selector `2E` and side marker `02` identify the left footplate; `2F` and `03` identify the right. The user confirmed the physical side, correcting the former reversed fallback labels. Configured names still take precedence. This mapping changes captions and graphics, not the transmitted raw selection or movement commands. The observed individual left-foot picture contains `02/3A/34` without `39`; the complete transaction is sufficient for its highlight. Incomplete or conflicting pictures still cannot move.

Without an ICS table, the existing same-family Axis Display/assignment fallback is retained: `AXIS_DISPLAY` (53) with `AXIS_CHANNEL` (52), otherwise `SM_AXIS_DISPLAY` (1445) with `SM_AXIS_ENABLED` (1437), otherwise `CXSM_AXIS_DISPLAY` (2127) with `CXSM_AXIS_CHANNEL` (2126). No masks or assignments from different families are combined. **Axis Active** (950) is marked “NOT USED” and has no storage mapping. These are static configuration filters; current selection still requires a completed seating-display transaction. A newly confirmed supported selection clears an old timeout, even if it arrives late, without restarting pulses or retrying the failed command. No controller configuration is changed.

Edit [seat_panel.ui](seat_panel.ui) with Qt Designer; the independently drawn seating diagram uses QGraphicsView. Function-code mapping is specific to the locally captured devices and is not a universal R-net seating map.

![Seating mode, German UI](../docs/screens/attendant-seating-de.png)

[Pending selection transfer](../docs/screens/attendant-seat-pending-en.png): the last confirmed configured function stays visible; movement is disabled until confirmation.

[ICS lift](../docs/screens/attendant-ics-lift-de.png) · [Backrest](../docs/screens/attendant-ics-backrest-de.png) · [Tilt](../docs/screens/attendant-ics-tilt-de.png) — offline rendering of received drawing commands, with generic captions.

[Left footplate](../docs/screens/attendant-ics-left-foot-en.png) · [Right footplate](../docs/screens/attendant-ics-right-foot-en.png) — corrected side examples, offline with generic English captions.

On 29 November 2026, the user confirmed successful Left/Right selection on the local system after the 250 ms pulse correction. See [validation scope](../docs/VALIDATION.md#ics-seating-follow-up--29-november-2026).

## Failure handling

- No takeover before confirmed module readiness and control acknowledgement.
- No joystick/speed output while a mode selection is pending or after return.
- Fresh UI input is required; its absence causes neutral and return after 250 ms. A held pointer/touch input is refreshed by the running UI every 50 ms.
- Focus changes preserve registration, ownership, profile/mode and speed. Joystick displacement returns to neutral. The running UI refreshes only neutral in the background; a new gesture is required to move after returning. Missing fresh UI updates still trigger the 250-ms watchdog and return.
- `002` RTR is the power-down barrier: no further output until the next power-on marker.
- Interface loss, send failures, conflicting identities and missing protocol acknowledgements stop the affected exchange. Receive connection retries are bounded in frequency; control requires another power-on cycle.
- One live app instance per interface. The sender also uses the same interface lease as dfreernet's controller helpers.

The protocol state machines target the known device arrangement. Earlier stationary-wheelchair tests confirmed enrollment/restart, takeover/return, direct mode changes, seating adjustment and the lowest speed setting. The user subsequently confirmed registration, deregistration, reconnect while the system is running, and control for this local configuration. Failure/termination paths also have offline coverage; this is not a general acceptance or endurance test.

## System tray and control suspension

```sh
qt_attendant/run.sh --start-in-tray
qt_attendant/run.sh --minimize-to-tray
qt_attendant/run.sh --no-tray
```

`--start-in-tray` starts hidden in the system tray. `--minimize-to-tray` hides the window there when minimized. The tray context menu also offers both settings and saves them for future launches. Command-line options affect the current launch. `--no-tray` ignores saved tray preferences and starts visibly. Diagnostic/offline launches do not use saved tray preferences; explicitly select `--offline --start-in-tray` for a local test.

- **Show window:** reopen the window; clicking the icon also restores it.
- **Hide to tray:** hide only the window. Registration, ownership, mode and speed remain intact, while the joystick becomes neutral. Moving after restoration requires a new gesture.
- **Suspend control:** immediately center the joystick, disable local controls and return existing ownership through the confirmed passenger-return exchange. The BGM stays registered and connected. A pending takeover is also returned if its confirmation arrives later. Once return is confirmed, the window hides in the tray; without prior ownership it hides immediately. Failed return keeps the window visible to show the error.
- **Resume control:** enable local controls after return completes. Ownership is never restored automatically; explicitly press **Take control** again. The window is restored. Mode and speed are preserved.
- **Quit:** restore the window if needed to show status, then use the normal return-before-exit handshake. X, Alt+F4 and ordinary window closing do not exit the app. Ctrl+C and SIGTERM still use the orderly termination path.

Suspension survives wheelchair power cycles while the app runs. It is not saved across app restarts. Without a system tray, the window remains accessible and ordinary closing is intercepted. `--no-tray` remains an explicit diagnostic/recovery override with ordinary window closing; if the tray disappears, a hidden window is restored. Automated screenshots force a visible window.

![Tray menu, German UI](../docs/screens/attendant-tray-de.png)

## Start automatically at Linux login

After building, run once:

```sh
python3 qt_attendant/tools/install_autostart.py
```

The installer creates `~/.config/autostart/dfreernet-attendant.desktop` (respecting `XDG_CONFIG_HOME`). At the next login, the existing RELEASE binary starts directly with `--start-in-tray --minimize-to-tray`, without rebuilding or requesting a password. If the desktop tray appears later, the app detects it and hides its initial window. The existing instance guard prevents a second emulator.

This autostart does not configure CAN network interfaces. Configure them through Linux or beforehand using `qt_attendant/run.sh`; if `can0` is missing/down, the app stays open and retries reception. A profile with a reconnect reference can verify an already registered BGM on the running bus; otherwise startup requires the next common power-on exchange. The private profile must be available as for a normal start.

Rerun the installer after moving the project. Disable the entry in Linux startup settings or remove this generated `.desktop` file to turn off autostart. `--preview` prints the entry without installing; `--mode DEBUG` selects an existing debug binary.

## Private profile

Without options, the app first looks for `enrollment.json` in Qt's application configuration directory, typically `~/.config/LocalRNet/qt_attendant/` on Linux. Otherwise the local build uses `build/attendant-enrollment-tables.json`. The existing local profile is sufficient here for starting without options.

The profile holds identity, challenge keys, four expected peers, full device identities and captured tables. Missing or invalid profiles abort before opening CAN. The old separate identity file is no longer needed.

Generate a profile from private original captures:

```sh
python3 qt_attendant/tools/build_enrollment_profile.py insys.txt startup.log \
  --output build/attendant-enrollment-tables.json
```

`startup.log` must contain a complete matching identity burst. The tool refuses to overwrite a different existing profile. Profiles, original captures, configurations and local analyses stay out of Git and are not installed with the application.

## Reconnect to an already running system

Augment the private profile from a successful normal startup of the registered original BGM:

```sh
python3 qt_attendant/tools/resume_reference.py \
  --profile build/attendant-enrollment-tables.json \
  --capture ctrlsys.txt --in-place
```

The tool requires matching complete identity bursts for all five slots, nine successful slot-0 POP reads and confirmed readiness of all devices. It adds `resume_reference`, retains a private `-before-resume.json` backup and transmits nothing on CAN. Profiles and captures remain private. The normal profile generator is unchanged; this reference is optional.

On app restart with CAN already running, repeated passenger heartbeats must first match the profile. The app then reads C8/C9 identities of all four peers using the established 78F/2F identification addressing, verifies their slot assignments and performs the known slot-0 configuration read exchange. Without an additional option, both opaque parameter values, flags and the profile-8 assignment must exactly match the reference. The separately verified CJSM2 profile can set `resume_reference.verify_jsm_registration: true`. Device identities, flags and profile 8 remain strict; the app additionally verifies JSM product ID 2 in slot 1 and reads 28 EEPROM bytes starting at `0x01A8`. It checks JSM slot 1, module count 5, PM slot 3, vendor slot 2 and the eight network announcement bytes against `announcement_keys`. The two opaque configuration readbacks may differ in this mode: they changed on the observed system while registration remained intact. The path only selects a volatile read cursor (ODI `0x100`) and uploads DWORDs (`0x104`); it never writes EEPROM contents. It is limited to this verified layout/device assignment, is not automatically enabled by the general reference tool, and rejects concurrent programmer requests. The reference for this local installation was extracted from the original capture and added.

Only then does the UI report **“Registered BGM active; takeover is available”**. Verification itself sends no identity bursts, initial tables, readiness resets, profile selection or joystick values. After the subsequent configuration read, normal app startup requests control once in the saved mode, still requiring PM confirmation. Manual take/return control remains available. Verification runs once per reconnection and closes an opened POP read session on cancellation when the connection is available. Different devices, unknown configuration or another active slot-0 sender keep controls disabled. A new `00C` cancels reconnect verification and starts the normal power-on path.

Offline preview of reconnect verification (synthetic interface):

![Registered resume](../docs/screens/attendant-registered-resume-de.png)

The user confirmed successful reconnect and control on the existing system. Reconnect remains experimental and limited to the verified device assignment and configuration reference; this does not establish compatibility with other systems or firmware.

## Diagnostics and offline verification

The [CJSM2 EEPROM notes](../docs/EEPROM.md) document the separate raw-memory read experiment, the enrollment-related field comparison and its limits. The BGM's automatic configuration read uses repository files; it does not perform this EEPROM probe.

```sh
qt_attendant/run.sh --offline
qt_attendant/run.sh --observe
qt_attendant/run.sh --play-capture capture.log
```

Offline playback of a synthetic capture:

![Widgets playback](../docs/screens/attendant-widgets-playback-de.png)

`run.sh` skips network setup for `--offline`, `--observe`, playback, help/version queries and automated UI checks. For `--observe`, the adapter must already be UP.

`--offline` opens no CAN interface and enables local simulation. `--observe` receives only and disables controls. Playback is entirely offline. Other diagnostic options include `--registration-only`, `--interface NAME`, `--enrollment-profile FILE` and `--language de_DE|en_US`. `--initial-enrollment` forces initial enrollment for one power-on only; normal startup determines the need from the observed system exchange. The old `--can-tx` and `--experimental-enrollment` gates are no longer required.

```sh
scripts/test.sh
```

Tests simulate `ip`/`sudo` commands to check can0/can1 setup and launch ordering. Other tests use pure state machines, saved captures, offline UI or a deliberately invalid interface name. There are no integration tests against a live wheelchair. Private capture checks skip when their files are unavailable. The subproject needs Qt Widgets, Bluetooth, 3DCore/3DRender/3DExtras, LinguistTools and Qt Test; see the [main development dependencies](../docs/DEVELOPMENT.md).

Passive capture remains available:

```sh
qt_attendant/tools/capture.sh startup can0 60
```

Logs stay in ignored `build/attendant-captures/`. This command starts no transmitter.

## Optional BLE remote control

Use **Enable BLE** in the main BGM window to start or stop the authenticated BLE service during the current session. The adjacent status reports advertising, authentication, active remote input or errors. Switching BLE off disconnects the remote and requests return if remote input was active. Start with `qt_attendant/run.sh --ble` to enable it automatically at launch. `qt_attendant/run.sh --ble-print-key` displays the private connection key and exits before CAN/Bluetooth access. The tray also offers **Show BLE connection key**. `--ble-key-file FILE` selects a private key file; use the same file for startup and display. Optional autostart installation accepts `--ble`.

Use `--ble-adapter ADDRESS` to select a specific local Bluetooth adapter. The saved Qt setting `ble/adapter` accepts the same MAC address. Without a configured address, Qt selects its default adapter.

The **native Android Studio app is a separate Kotlin/Gradle project** in [`android_bgm_remote/`](../android_bgm_remote/README.md), with no Qt/NDK dependency. A Linux Qt development client is in [`qt_bgm_remote/`](../qt_bgm_remote/README.md). The Linux server needs Qt Bluetooth, BlueZ, a peripheral-capable adapter and authenticated numeric/passkey pairing through a desktop agent.

Android controls the existing BGM paths, including confirmed takeover/return, mode, speed, joystick and seat selection. An authenticated link never takes control by itself. Local return/pause remains available; remote input expires independently of local UI heartbeats. Loss of input/status or connection neutralizes and requests return; resume never automatically takes control. Disconnect the original BGM before using its emulated identity. See the [setup instructions](../android_bgm_remote/README.md) and [wire protocol](../docs/BGM-BLE-PROTOCOL.md). Offline checks do not establish physical BLE/CAN compatibility.
