# R-Net Steuerung für Android

[English](README.md) | [Deutsch](README.de.md)

Eigenständiges **Android-Studio-/Gradle-Projekt** mit Kotlin, Android Views und Canvas. Die Android-App benötigt weder Qt noch CMake oder NDK. Der Linux-BLE-Server bleibt im Unterprojekt [`qt_attendant`](../qt_attendant/README.de.md). [`qt_bgm_remote`](../qt_bgm_remote/README.md) dient separat als Linux-Entwicklungsclient.

```text
Android-App ── authentifiziertes Bluetooth LE ── Linux-BGM ── galvanisch getrennter SocketCAN-Adapter ── R-net
```

Die App bietet Übernehmen/Zurückgeben, Modus und Speed, einen gehaltenen Joystick mit vollem Ausschlag sowie Sitzachsenwahl mit Vorherige/Nächste einschließlich bestätigtem Umlauf und gehaltenem Hoch/Runter. Pausieren/Fortsetzen ist ebenfalls vorhanden. Profil-, Modus- und Achsennamen stammen aus der Linux-Konfiguration. Die Sitzgrafik zeigt die gewählte Achse, keine gemessene Position. Über BLE gibt es ausschließlich diese Bedienfunktionen, keine freien CAN-Nachrichten oder Konfigurationsschreibzugriffe.

Experimentelle Rollstuhlsteuerung: Die vorhandenen Prüfungen für BGM-Anmeldung und CAN-Bestätigungen bleiben wirksam. **Das originale BGM muss bei Verwendung seiner emulierten Kennung abgeklemmt sein.** Ein erster Hardwaretest erfordert einen ausdrücklich freigegebenen Versuch am stationären Rollstuhl. APK-Build und Offline-Demo bestätigen keine Hardwarekompatibilität.

## In Android Studio öffnen

1. **Open** wählen und diesen Ordner `android_bgm_remote/` öffnen, nicht das gesamte Repository oder nur `app/`.
2. Gradle synchronisieren lassen. Als Gradle-JDK das mit Android Studio gelieferte **JDK 21** verwenden; Java 25 eignet sich für diese Gradle-Version nicht.
3. Im SDK Manager **Android SDK Platform 35** und **Build Tools 35.0.0** installieren. Den lokalen SDK-Pfad speichert Android Studio in der ignorierten `local.properties`.
4. Die Run-Konfiguration `app` und ein Android-Gerät ab Android 9/API 28 auswählen. Der Build ist unabhängig vom Linux-CMake-Projekt.

Festgelegt sind Gradle 8.13 mit Wrapper, Android Gradle Plugin 8.13.2, Kotlin 2.2.10, compile/target SDK 35 und JVM-Bytecode 17. [Android Studio Otter 2 / 2025.2.2](https://developer.android.com/studio/releases#android_gradle_plugin_and_android_studio_compatibility) oder eine kompatible neuere Version unterstützt dieses AGP. Beim ersten Sync werden Abhängigkeiten heruntergeladen; danach ist mit gefülltem Cache `--offline` möglich.

Build im Terminal aus diesem Ordner:

```sh
export JAVA_HOME=/pfad/zu/android-studio/jbr
export ANDROID_HOME=/pfad/zu/Android/Sdk
./gradlew testDebugUnitTest lintDebug assembleDebug
```

APK: `app/build/outputs/apk/debug/app-debug.apk`, signiert mit dem lokalen Debug-Schlüssel. Produktionssignierung ist nicht hinterlegt. Testergebnisse und Berichte stehen unter `app/build/test-results/` und `app/build/reports/`. SDKs, Schlüssel, `.idea`, `.gradle` und Build-Ausgaben werden nicht eingecheckt.

## Mit Linux verbinden

Auf Linux aus dem Repository-Hauptordner:

```sh
qt_attendant/run.sh --ble
# Schlüssel lokal anzeigen; öffnet weder CAN noch Bluetooth:
qt_attendant/run.sh --ble-print-key
```

Mit `--ble-key-file /absoluter/pfad` kann bei beiden Aufrufen dieselbe eigene Schlüsseldatei gewählt werden. Auch das Tray-Menü bietet **BLE-Verbindungsschlüssel anzeigen**. Ohne `--ble` bleibt BLE ausgeschaltet. Einen bereits laufenden Linux-BGM vor dem Neustart mit `--ble` über **Beenden** im Tray-Kontextmenü vollständig schließen; pro Interface darf nur eine Instanz laufen. Ein ausdrücklich gewünschter BLE-Autostart lässt sich mit `python3 qt_attendant/tools/install_autostart.py --ble` einrichten; der Quelltext ändert keinen vorhandenen Autostart.

Der Linux-Adapter muss BLE-Peripheral-Werbung unterstützen und BlueZ muss laufen. Ein Bluetooth-Kopplungsagent des Desktops muss verfügbar sein. Der Dienst verlangt verschlüsselte, authentifizierte Kopplung mit Zahlenvergleich/Passkey auf beiden Geräten. Adapter oder Agenten, die nur unauthentifiziertes „Just Works“ anbieten, erhalten keinen Zugriff auf die geschützten Bedienelemente.

In Android **BGM suchen** wählen, Geräte in der Nähe erlauben (Android 12+) beziehungsweise Standortzugriff für die BLE-Suche (Android 9–11). `RNet-BGM` auswählen, den 32-stelligen Linux-Verbindungsschlüssel eintragen und **Verbinden** wählen. Bei Android 9–11 muss gegebenenfalls auch der Standortschalter des Systems eingeschaltet sein. Die Betriebssystem-Kopplung auf beiden Geräten bestätigen. Der Verbindungsschlüssel ist unabhängig vom vorübergehenden Bluetooth-Kopplungscode.

Eine Verbindung übernimmt die Kontrolle nicht automatisch. Nach bestätigter BGM-Anmeldung auf Linux ausdrücklich **Übernehmen** wählen. Android muss im Vordergrund bleiben. Loslassen des Joysticks oder von Hoch/Runter sendet Neutralstellung. Hintergrund, Fokusverlust, ausbleibender Status oder Verbindungsabbruch stoppen die Ferneingabe und fordern auf Linux die Rückgabe an. Nach erneutem Verbinden ist wieder eine ausdrückliche Übernahme erforderlich. Fortsetzen übernimmt ebenfalls nicht automatisch und bleibt bis zur bestätigten Rückgabe gesperrt. Die lokale Rückgabe/Pause auf Linux bleibt während der Fernsteuerung bedienbar.

Der Schlüssel liegt in privaten App-Einstellungen; Android-Backups sind ausgeschaltet. Nicht weitergeben, in Screenshots zeigen oder einchecken. Für einen Schlüsselwechsel den BLE-Server beenden, seine gewählte Schlüsseldatei entfernen/ersetzen, neu starten und den gespeicherten Android-Schlüssel aktualisieren.

## Offline-Vorschau

Debug-Builds unterstützen eine ausdrücklich aktivierte Demo ohne Bluetooth oder CAN. Ausschließlich die Gerätekennung des separaten Emulators verwenden:

```sh
adb -s emulator-5580 install -r app/build/outputs/apk/debug/app-debug.apk
adb -s emulator-5580 shell am start -S -n org.dfreernet.bgmremote/.MainActivity --ez demo true --es language en
adb -s emulator-5580 shell am start -S -n org.dfreernet.bgmremote/.MainActivity --ez demo true --ez seating true --es language de
```

Aktueller Prüfstand und offene Geräteprüfungen: [Validierung](../docs/VALIDATION.de.md).

Die JVM-Tests für Protokoll und Sitznavigation benötigen keinen Emulator. Feste Testvektoren stimmen mit der Qt-Implementierung überein; ungültige Pakete, Wiederholungen/Frische und die Linux-Eingabehoheit werden offline geprüft. Android-/BlueZ-Kopplung, Funklaufzeiten und reale Steuerung müssen separat an Hardware getestet werden. Siehe [BLE-Protokoll](../docs/BGM-BLE-PROTOCOL.md).

### Adapter kann nicht gleichzeitig BLE-Maus und BGM anbieten

Peripheral-Unterstützung allein garantiert keine gleichzeitige BLE-Verbindung als Central und verbindbare Werbung. Beim lokalen Bluetooth-4.0-Adapter fehlt LE-State-Bit 35; Linux lehnt die verbindbare BGM-Werbung bei verbundener LOGI-M240-BLE-Maus mit `Invalid Parameters (0x0d)` ab. Ohne diese Mausverbindung findet das Galaxy Tab den Dienst erfolgreich. Eine anders angeschlossene Maus oder ein separater Bluetooth-Adapter mit passenden gleichzeitigen Rollen ist erforderlich. Andere Geräte nicht automatisch trennen. Der aktualisierte Linux-BGM zeigt Werbefehler getrennt vom CAN-Zustand und versucht BLE nach dem Trennen eines Bluetooth-Geräts einmal erneut; der CAN-Teilnehmer wird dabei nicht neu gestartet. Ein bereits gekoppelter Linux-Rechner kann unter seinem gespeicherten Systemnamen erscheinen (hier `nadhh`), obwohl die Werbung `RNet-BGM` heißt.
