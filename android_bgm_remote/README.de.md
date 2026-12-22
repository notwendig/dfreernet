# Qt-BGM für Android und Linux

[BLE-Verbindung ausschließlich zur rnetbridge](../docs/BGM-ARCHITECTURE.de.md).


[English](README.md) | [Deutsch](README.de.md)

Android und Linux kompilieren dieselbe BGM-Oberfläche aus
[`qt_attendant/attendant_window.ui`](../qt_attendant/attendant_window.ui) und
[`attendant_window.cpp`](../qt_attendant/attendant_window.cpp). Joystick,
Sitzbedienfeld, Seitentasten, Batterieanzeige, Geschwindigkeitsanzeige,
Hotkeys und Einstellungen stammen aus denselben Qt-Widgets. Das 3D-Sitzmodell
und seine Bewegungspfeile kommen aus derselben Qt3D-Implementierung und demselben
CAD-Asset. Änderungen an dieser Oberfläche gelten für beide Plattformen.

Beide Plattformen verwenden `RemoteUiController` und denselben `RemoteClient`
aus `qt_bgm_remote/`. Die rnetbridge übernimmt Registrierung, Steuerung und
CAN-Auswertung. Dieses Verzeichnis enthält den CMake-Einstieg für Android.

## Android-APK bauen

Benötigt werden Qt 6.10 oder neuer für Android ARM64, ein zur Qt-Version
passendes Linux-Host-Kit mit Qt-Werkzeugen, Qt Bluetooth, Qt3D, Android SDK,
NDK, CMake, Ninja und ein mit Gradle kompatibles JDK.

Der hier geprüfte Build verwendet Qt 6.11.2, Android SDK 35, NDK 29.0.13846066,
JDK 25 und den mit Qt gelieferten Gradle-Wrapper 9.3.1.

```bash
export JAVA_HOME=/usr/lib/jvm/java-25-openjdk
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
./android_bgm_remote/build-qt.sh
```

Das Skript verwendet standardmäßig `build/qt-android/6.11.2/` mit den Kits
`gcc_64` und `android_arm64_v8a`. Mit `BGM_QT_ROOT`, `ANDROID_NDK_ROOT` und
`BGM_ANDROID_BUILD` können andere lokale Pfade eingestellt werden.
Die APK liegt unter `build/bgm-android-qt/qt_bgm_remote/android-build/build/outputs/apk/`.
Es handelt sich um einen lokalen Debug-Build. Produktionssignierung ist nicht eingerichtet.

## BLE-Verbindung

In der App **Suchen** wählen, die **rnetbridge** auswählen, ihren privaten
32-stelligen Verbindungsschlüssel eingeben und **Verbinden** wählen.
Bluetooth-Berechtigung erteilen und den Kopplungscode aus der USB-Konsole der
rnetbridge in der Systemkopplung eingeben. Danach ausdrücklich **Übernehmen**
wählen; das Verbinden allein übernimmt keine Steuerung.

Die gemeinsame Menüoberfläche bietet auch Pausieren/Fortsetzen. Loslassen,
Fokusverlust, Hintergrund und Status-Timeout führen zur Neutralstellung bzw.
Rückgabe. Nach erneutem Verbinden ist eine neue ausdrückliche Übernahme nötig.

Die rnetbridge überträgt Seitentastenbelegung, Batterie, Fahrtelemetrie und
bestätigte Sitzauswahl. Es gibt keinen Linux-BLE-Server als Zwischenstation.
Fehlende Messwerte bleiben unbekannt; Funktionen ohne Zuordnung bleiben inaktiv.

## Gemeinsamen Client unter Linux prüfen

```bash
cmake --build build/RELEASE --target bgm_remote
build/RELEASE/bgm_remote --demo --language de_DE
build/RELEASE/bgm_remote --demo --seating --language de_DE
```

Die Demo öffnet keine BLE- oder CAN-Verbindung. Hardwarebewegungen und
Funklaufzeiten erfordern eigene freigegebene Hardwaretests.

Die bisherigen Kotlin-/Gradle-Dateien sind als Migrationsbestand vorhanden.
Der neue unterstützte Android-Build startet über `CMakeLists.txt` und
`build-qt.sh` und verwendet die gemeinsame Qt-Oberfläche.

[BLE-Protokoll](../docs/BGM-BLE-PROTOCOL.md) · [Linux-BGM](../qt_attendant/README.de.md)
