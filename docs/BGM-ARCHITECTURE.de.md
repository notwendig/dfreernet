# BGM: BLE-Clients und rnetbridge

Android und Linux verwenden dieselbe Qt-Oberfläche und denselben BLE-Client.
Die BGM besitzt keinen eigenen CAN-Zugang und keinen WLAN-Steuerkanal.

```mermaid
flowchart LR
    A[Android-BGM Qt] <-->|BLE: Befehle und Status| R[rnetbridge FreeRTOS]
    L[Linux-BGM Qt] <-->|BLE: Befehle und Status| R
    R <-->|austauschbarer CAN-Transport| T{Transport}
    T <-->|aktuell: authentifiziertes WLAN| G[nadhh Gateway]
    G <-->|can0 125 kbit/s| C[R-net Rollstuhl]
    T <-->|Endausbau: CAN_1 direkt| C
```

Die BLE-Verbindungen sind Alternativen: Es bedient jeweils eine authentifizierte
BGM die rnetbridge. Die endgültige rnetbridge bleibt am Rollstuhl angeschlossen;
nadhh, WLAN und der Gateway entfallen dann. BLE bleibt der einzige Zugang der
BGM-Apps. Eine App kann beendet werden, ohne das CAN-Modul neu registrieren zu
müssen.

| Aufgabe | Zuständig |
| --- | --- |
| Qt-GUI, Joystick-Kreisgrenze, Hotkeys, Dialoge | Gemeinsame BGM-App |
| BLE-Kopplung, Authentifizierung, Sitzungsnummern | App und rnetbridge |
| R-net-Registrierung und Identitätsprüfung | rnetbridge |
| Steuerungsübernahme/-rückgabe und CAN-Bestätigungen | rnetbridge |
| Zyklische Eingaben, Neutralfreigabe, Watchdogs | rnetbridge |
| Batterie, Geschwindigkeit, Weg, Sitzauswahl | rnetbridge wertet CAN aus und sendet BLE-Status/Metadaten |
| Weiterleitung sämtlicher CAN-Frames über WLAN | Vorübergehender nadhh-Gateway |

## Programme und Quellen

- Linux: `build/RELEASE/qt_attendant` (alternativ `bgm_remote`).
- Android: `android_bgm_remote/build-qt.sh`, Ziel `bgm_remote`.
- Beide: `qt_bgm_remote/main.cpp`, `remote_client.*`, `remote_ui_controller.*`
  und die gemeinsamen Widgets in `qt_attendant/bgm_ui.cmake`.
- Firmware: `rnetbridge/core/bgm.*`, `control.*`, `registration.*`, `seating.*`.
- Transport: `rnetbridge/core/can_transport.hpp`, Implementierungen in
  `rnetbridge/main/can_transport.cpp`.

`qt_attendant_can_legacy` ist ausschließlich das frühere direkte CAN-Werkzeug
für Regressionstests und Diagnose. Es wird nicht installiert und ist kein
BGM-Startprogramm. Es darf nicht parallel zum Gateway auf can0 gestartet werden.

Die App akzeptiert nur den BLE-Dienst der rnetbridge und deren Backend-Markierung.
Es gibt keinen Rückfall auf einen Linux-BLE-Server oder direkten CAN-Zugriff.
`--ble` bleibt als wirkungslose Kompatibilitätsoption für alte Autostart-Einträge;
die App arbeitet immer als BLE-Client.

## Verhalten bei Unterbrechungen

Eine Verbindung löst keine Steuerungsübernahme aus. Diese verlangt eine
bewusste Bedienung, eine geprüfte Registrierung und frische Controller-Frames.
Nach bestätigter Übernahme ist zuerst ein neuer Neutralwert erforderlich.
Bei BLE-Trennung, fehlenden Eingaben über 250 ms, Pause oder App-Hintergrund
endet die Freigabe. Die rnetbridge fordert bei vorhandenem CAN-Transport die
Rückgabe an; eine verspätete Übernahmebestätigung führt ebenfalls zur Rückgabe.
Eine Wiederverbindung setzt keine alte Bewegung fort.

CAN-Bestätigungen haben einen eigenen Timeout. Beim Verlust des CAN-Transports
werden Übernahme und Eingaben verworfen. Der direkte CAN-Treiber stoppt bei
Sende-/Busfehlern, statt alte Sendewarteschlangen nachträglich auszugeben; dafür
ist derzeit ein Modulneustart erforderlich. Der direkte Hardwaretest steht aus.

## Konfiguration und Endausbau

Der Firmware-Build übernimmt das private Registrierungsprofil und optional
`rnetbridge/private/ui-config.json`. Diese Datei enthält die dazu passende,
zuvor aus dem Rollstuhl gelesene Konfiguration für Namen, Sitzfunktionen,
Tasten und Batteriewarnungen. Es ist eine gespeicherte Konfiguration; ein
vollständiger automatischer Neuleseablauf ist noch nicht auf dem ESP32 umgesetzt.
Ohne bestätigte Zuordnung bleiben Sitzbewegungen gesperrt.

Für den Endausbau in `idf.py menuconfig` **Direct Waveshare CAN_1** wählen.
**Enable Wi-Fi status and gateway connectivity** kann dann ausgeschaltet werden.
Die BLE-Apps und der Steuerungskern bleiben unverändert. CAN_1: GPIO15 TX,
GPIO16 RX, 125 kbit/s. CAN_2 ist nicht implementiert.

## Lesender Verbindungstest

```bash
QT_QPA_PLATFORM=offscreen build/RELEASE/qt_attendant --probe
```

Dieser Test sucht und koppelt die rnetbridge, authentifiziert den Dienst und
liest Status und Anzeige-Metadaten. Er fordert keine Steuerungsübernahme und
sendet keine Fahr- oder Sitzbefehle. Der Schlüssel wird standardmäßig aus
`~/.config/LocalRNet/qt_attendant/ble-key` gelesen; alternativ `--key-file DATEI`.
Für die erste Kopplung den Passkey aus der USB-Konsole der rnetbridge verwenden.

## Erstregistrierung und Fehler 8108

Die erste Anmeldung überträgt das vollständige Tabellenprofil. Erst der geprüfte
Peer-Datensatz `1EC42040#0103000000000000` erlaubt die sieben
Konfigurationsabfragen; sie laufen noch während der Tabellenübertragung.
Nach Abschluss beider Abläufe bleibt die Steuerung bis zu einem neuen
R-net-Einschaltablauf gesperrt. Die Neustartsperre liegt in NVS und überlebt
WLAN-Abbruch und ESP32-Neustart. Vorläufige Slotzuordnungen geben keine
Konfigurationsabfragen frei; RTR-Anfragen werden korrekt berücksichtigt.

Frühere Hardwaretests lösten JSM 8108 aus. Die korrigierte Anmeldung wurde
inzwischen am Rollstuhl vollständig geprüft: 275 Tabellenframes und sieben
Konfigurationswechsel, danach Neustart und bestätigte Registrierung. Der Bediener
bestätigte, dass kein Fehler angezeigt wird. Entscheidend für die Empfangslatenz
war zusätzlich `waveusbcan_b poll_interval_ms=1` statt 20 ms. Der TLS-Gateway
läuft; Steuerungsübernahme und Bewegungen wurden nicht getestet.

Die optionale UDP-Variante ist separat beschrieben: [DTLS/UDP](../rnetbridge/UDP.de.md).

## Funkpause im vorübergehenden WLAN-Betrieb

Der ESP32-S3 teilt die Funkzeit zwischen WLAN und BLE. Im lokalen Vergleich
lag der Ping mit BLE bei 21–57 ms, ohne initialisierten BLE-Controller bei
1,4–3,1 ms. WLAN-Funkpriorität allein beseitigte die Ausreißer nicht ausreichend.
Die Seriennummer-Arbitrierung darf deshalb nicht gleichzeitig mit BLE laufen.

Im WLAN-Transport bleibt BLE bis zur bestätigten R-net-Registrierung aus.
Bei einem neuen R-net-Einschaltablauf oder Registrierungsverlust wird die
BLE-Sitzung beendet und der Controller vollständig deinitialisiert, bevor
weitere Registrierungsantworten gesendet werden. Nach erfolgreicher Anmeldung
startet BLE wieder; App erneut verbinden und Steuerung ausdrücklich übernehmen.
Der HTTP-Status `ble_active` zeigt den Funkzustand. Beim direkten CAN-Transport
bleibt BLE unabhängig vom Registrierungsvorgang eingeschaltet.

## Linux-Diagnose

Bei unerwarteter Rückgabe an den JSM lassen sich BLE-Statuswechsel, Bedienaktionen
und der konkrete Trennungsgrund im Terminal protokollieren:

```bash
QT_LOGGING_RULES='dfreernet.bgm.ble.debug=true' qt_attendant
```

Die Ausgabe enthält keine Schlüssel oder signierten Befehlsdaten. Zeitgleich kann
ein passiver CAN-Mitschnitt zeigen, ob die Rückgabe von der BGM oder dem JSM
ausgeht. Ein lesender `--probe` fordert keine Steuerungsübernahme an.
