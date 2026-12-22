# Shared Qt BGM BLE client

[Current architecture: BLE-only rnetbridge clients](../docs/BGM-ARCHITECTURE.md).


Android and Linux use the BGM view from `../qt_attendant/attendant_window.ui`
and `attendant_window.cpp`, including shared Qt Widgets, hotkeys, settings and
the Qt3D seat. `remote_ui_controller.*` binds this view to `RemoteClient`.
The Android CMake entry point and APK instructions are in
[`android_bgm_remote/`](../android_bgm_remote/README.md).

Build through `scripts/build.sh`, then run an offline preview:

```sh
build/RELEASE/bgm_remote --demo --language en_US
build/RELEASE/bgm_remote --demo --seating --language de_DE
```

For a physical BLE connection, launch without `--demo`, search for rnetbridge and enter its private connection key. This client requires Qt 6.10+ Widgets/Bluetooth/3DCore/3DRender/3DExtras and an appropriate Bluetooth adapter/agent. It is a development tool; hardware pairing and timing are not established by offline tests. No CAN interface is opened by the client itself.

![Offline drive preview](../docs/screens/bgm-remote-drive-en.png)

![Offline seating preview](../docs/screens/bgm-remote-seating-de.png)

[BLE protocol](../docs/BGM-BLE-PROTOCOL.md) · [Linux BGM](../qt_attendant/README.md)
