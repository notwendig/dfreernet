# Shared Qt BGM for Android and Linux

[Deutsch](README.de.md) · [Architecture](../docs/BGM-ARCHITECTURE.md)

Android and Linux compile the same BGM view from
`qt_attendant/attendant_window.ui` and `attendant_window.cpp`: joystick, seating,
softkeys, battery, measured speed, hotkeys, settings and the Qt3D seat model.
Both use `RemoteUiController` and the same `RemoteClient` from `qt_bgm_remote/`.
Both communicate only with rnetbridge over bidirectional BLE. Registration,
control takeover/return and CAN decoding run on rnetbridge. Linux does not act
as a BLE server or open CAN for BGM.

## Build the Android APK

Required: Qt Android ARM64 and matching Linux host tools, Qt Bluetooth/Qt3D,
Android SDK/NDK, CMake, Ninja and a Gradle-compatible JDK. The verified kit uses
Qt 6.11.2, Android SDK 35, NDK 29.0.13846066, JDK 25 and Qt's Gradle 9.3.1 wrapper.

```bash
export JAVA_HOME=/usr/lib/jvm/java-25-openjdk
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
./android_bgm_remote/build-qt.sh
```

Defaults use `build/qt-android/6.11.2/{gcc_64,android_arm64_v8a}`. Override through
`BGM_QT_ROOT`, `ANDROID_NDK_ROOT` and `BGM_ANDROID_BUILD`.
The debug APK is under `build/bgm-android-qt/qt_bgm_remote/android-build/build/outputs/apk/`.
Production signing is not configured.

## BLE connection

Choose **Search**, select **rnetbridge**, enter its private 32-character connection
key and choose **Connect**. Grant Bluetooth permission and enter the pairing
passkey shown on rnetbridge's USB console. Connecting alone never takes control;
choose **Take** explicitly afterwards.

Release, focus/background changes and timeouts neutralize inputs or request
return. Reconnecting requires explicit takeover again. rnetbridge supplies
button assignments, battery, driving telemetry and confirmed seating selection.
Missing measurements remain unknown and unassigned functions remain inactive.
The firmware currently uses enrollment-matched stored configuration for labels
and assignments; a complete automatic configuration reread on ESP32 is pending.

## Linux and offline preview

```bash
cmake --build build/RELEASE --target qt_attendant bgm_remote
build/RELEASE/qt_attendant --demo --language de_DE
build/RELEASE/qt_attendant --demo --seating --language en_US
```

Demo mode opens neither BLE nor CAN. Physical motion and radio timing require
hardware testing. `--probe` is a read-only BLE authentication/status check.

The previous Kotlin/Gradle implementation remains as migration material. The
supported Android build uses `CMakeLists.txt`, `build-qt.sh` and the shared Qt view.

[BLE protocol](../docs/BGM-BLE-PROTOCOL.md) · [Linux BGM](../qt_attendant/README.md)
