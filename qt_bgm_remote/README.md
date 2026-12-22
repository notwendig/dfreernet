# Linux BLE development client

This optional Qt Widgets client previews and exercises the Linux BGM BLE protocol. The **Android Studio app is a separate native Kotlin project in [`android_bgm_remote/`](../android_bgm_remote/README.md)**. Android builds use its Gradle wrapper and do not use this directory or a Qt Android SDK.

Build through `scripts/build.sh`, then run an offline preview:

```sh
build/RELEASE/bgm_remote --demo --language en_US
build/RELEASE/bgm_remote --demo --seating --language de_DE
```

For a physical BLE connection, launch without `--demo`, search for the Linux BGM and enter its private connection key. This client requires Qt 6.10+ Widgets/Bluetooth/3DCore/3DRender/3DExtras and an appropriate Bluetooth adapter/agent. It is a development tool; hardware pairing and timing are not established by offline tests. No CAN interface is opened by the client itself.

![Offline drive preview](../docs/screens/bgm-remote-drive-en.png)

![Offline seating preview](../docs/screens/bgm-remote-seating-de.png)

[BLE protocol](../docs/BGM-BLE-PROTOCOL.md) · [Linux BGM](../qt_attendant/README.md)
