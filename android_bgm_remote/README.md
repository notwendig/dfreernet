# R-Net Control for Android

[English](README.md) | [Deutsch](README.de.md)

Standalone **Android Studio / Gradle project** in Kotlin, using Android Views and Canvas. No Qt, CMake or NDK is needed to build the Android app. The Linux BLE server remains in [`qt_attendant`](../qt_attendant/README.md). [`qt_bgm_remote`](../qt_bgm_remote/README.md) is a separate Linux development client.

```text
Android app ── authenticated Bluetooth LE ── Linux BGM ── isolated SocketCAN adapter ── R-net
```

The app provides explicit take/return control, mode and speed selection, a full-range held joystick, seat-axis Previous/Next with confirmed wrap, held Up/Down, and pause/resume. Configured profile, mode and axis names come from Linux. The seat illustration marks the selected actuator; it does not measure actuator position. Radio access exposes these controls only, with no raw CAN or configuration-write interface.

This is experimental wheelchair-control software. The existing BGM registration and CAN confirmation checks remain in force. **Disconnect the original physical BGM** when using its emulated identity. First physical validation requires an explicitly authorized, stationary-chair test. An APK build and offline demo do not establish hardware compatibility.

## Open in Android Studio

1. Choose **Open** and select this `android_bgm_remote/` directory, not the repository root or `app/`.
2. Let Gradle sync. Use Android Studio's bundled JDK 21 as the Gradle JDK (Java 25 is unsuitable for this Gradle version).
3. Install **Android SDK Platform 35** and **Build Tools 35.0.0** in SDK Manager. Android Studio stores the machine-specific SDK path in ignored `local.properties`.
4. Select the `app` run configuration and an Android 9+ (API 28+) device. Builds are independent of the Linux CMake build.

Pinned tools: Gradle 8.13 wrapper, Android Gradle Plugin 8.13.2, Kotlin 2.2.10, compile/target SDK 35, JVM bytecode 17. [Android Studio Otter 2 / 2025.2.2](https://developer.android.com/studio/releases#android_gradle_plugin_and_android_studio_compatibility) or a compatible newer version supports this AGP. Initial sync downloads dependencies; subsequent builds can use `--offline` once cached.

Command-line build from this directory:

```sh
export JAVA_HOME=/path/to/android-studio/jbr
export ANDROID_HOME=/path/to/Android/Sdk
./gradlew testDebugUnitTest lintDebug assembleDebug
```

APK: `app/build/outputs/apk/debug/app-debug.apk`. It is a development APK signed with the local debug key. Production signing credentials are intentionally absent. Tests and reports are under `app/build/test-results/` and `app/build/reports/`. SDKs, keys, `.idea`, `.gradle`, and build output stay out of Git.

## Connect to Linux

On Linux, from the repository root:

```sh
qt_attendant/run.sh --ble
# Display the secret locally; this command opens neither CAN nor Bluetooth:
qt_attendant/run.sh --ble-print-key
```

The optional `--ble-key-file /absolute/path` selects the same private key file for both commands. The normal tray menu also offers **Show BLE connection key**. BLE is off unless `--ble` is given. Exit an already running Linux BGM through **Quit** in its tray context menu before restarting with `--ble`; only one instance may own an interface. For an explicitly selected BLE autostart entry, use `python3 qt_attendant/tools/install_autostart.py --ble`; adding the source does not change an existing autostart entry.

The Linux adapter must support BLE peripheral advertising, and BlueZ must be running. Keep a desktop Bluetooth pairing agent available. The service requires encrypted, authenticated pairing: confirm a numeric comparison/passkey on both devices. An adapter/agent that offers only unauthenticated “Just Works” pairing cannot access the protected controls.

On Android, choose **Find BGM**, grant Nearby devices access (Android 12+) or location access for BLE scanning (Android 9–11), select `RNet-BGM`, enter the Linux 32-character connection key and choose **Connect**. On Android 9–11 the system Location switch may also need to be enabled for discovery. Confirm OS pairing on both screens. The connection key is separate from the temporary Bluetooth pairing code.

An authenticated connection does not take control automatically. Wait until Linux has verified BGM registration, then choose **Take control**. Android must remain in the foreground. Releasing the joystick or Up/Down sends neutral input. Backgrounding the app, losing focus, stale status or a lost connection stops remote input and requests return on Linux. A new connection always requires an explicit takeover. Pause/resume never takes control by itself; resume remains unavailable while the existing return is unconfirmed. Local Linux return/pause remains available while Android controls the BGM.

The connection key stays in private app preferences with Android backup disabled. Do not share it, commit it or include it in screenshots. To replace it, stop the BLE server, remove/replace its selected key file, restart and update the Android app's saved key.

## Offline preview

Debug builds accept an explicit demonstration intent. It opens no Bluetooth connection and transmits no CAN. Use a dedicated emulator serial:

```sh
adb -s emulator-5580 install -r app/build/outputs/apk/debug/app-debug.apk
adb -s emulator-5580 shell am start -S -n org.dfreernet.bgmremote/.MainActivity --ez demo true --es language en
adb -s emulator-5580 shell am start -S -n org.dfreernet.bgmremote/.MainActivity --ez demo true --ez seating true --es language de
```

Current verification and remaining device checks: [validation](../docs/VALIDATION.md).

Protocol and seat-navigation JVM tests do not need an emulator. Cross-language vectors match the Qt implementation; malformed packets, replay/freshness and Linux input-authority checks are tested offline. Real Android-to-BlueZ pairing, radio timing and physical control still need a separate hardware test. See the [BLE wire protocol](../docs/BGM-BLE-PROTOCOL.md).

### Adapter cannot advertise while a BLE mouse is connected

A controller may support the peripheral role without supporting a simultaneous central-role BLE connection and connectable advertising. The local Bluetooth 4.0 adapter reports no LE state bit 35; Linux therefore rejects connectable BGM advertising while the LOGI M240 BLE mouse is connected, with `Invalid Parameters (0x0d)`. The Galaxy Tab successfully discovers the service when that mouse connection is absent. Use a separately connected mouse or a separate Bluetooth adapter with the required concurrent roles. Do not disable unrelated devices automatically. The updated Linux BGM displays advertising failures separately from CAN state and retries once after a Bluetooth-device disconnect; it does not restart the CAN participant. A previously paired Linux computer may appear as its cached system name (here `nadhh`), even when the advertised name is `RNet-BGM`.
