# rnetbridge 0.3.0

FreeRTOS-/ESP-IDF-6.1.1-Anwendung für Waveshare ESP32-S3-CAN-2CH-U.

## Architektur und Funktionsumfang

`can0 auf nadhh ↔ SocketCAN/TLS-Gateway ↔ WLAN ↔ ESP32-Registrierung`

Der Linux-Gateway leitet sämtliche klassischen CAN-Frames bidirektional weiter,
einschließlich Standard-/Extended-IDs, RTR und DLC. Eigene Sendungen werden nicht
zurückgespiegelt. Es gibt keine CAN-ID-Filterung. CAN-Fehler beenden die Sitzung.
Die Verbindung verwendet TLS 1.2 mit einem privaten 256-Bit-PSK und AES-GCM.
Heartbeats laufen alle 50 ms; nach 250 ms ohne Empfang wird getrennt.
Veraltete Daten und Warteschlangen werden beim Verbindungswechsel verworfen.

Die BGM-Registrierung läuft auf dem ESP32 und kennt ausschließlich die
`CanTransport`-Schnittstelle. Sie unterstützt den Einschaltablauf und die
Wiederanmeldung anhand des vorhandenen privaten Registrierungsprofils.
Identitäten, Konfiguration und vorhandene JSM-Registrierung werden geprüft.
Die Wiederanmeldung schreibt keine EEPROM-Daten. Ein belegter BGM-Kanal führt
zum Abbruch. Der Gateway übernimmt keine Registrierung.

Die spätere direkte CAN-Anbindung wird in menuconfig durch **Direct CAN_1**
ausgewählt: GPIO15 TX, GPIO16 RX, 125 kBit/s. Dieselbe Registrierung bleibt
unverändert. CAN_2/XL2515 wird noch nicht verwendet. Der direkte Treiber ist
kompiliert, aber noch nicht am physisch angeschlossenen ESP32-CAN getestet.

Android und Linux kommunizieren ausschließlich bidirektional per BLE mit der
rnetbridge. Die Firmware verarbeitet die typisierten BLE-Bedienbefehle und
übernimmt CAN-Übernahme/-Rückgabe, Neutralfreigabe und Eingabe-Watchdog.
Bestätigte Sitzauswahl und gemessene Fahrtelemetrie gehen per BLE zurück.
Siehe [Gesamtarchitektur und Grenzen](../docs/BGM-ARCHITECTURE.de.md).
`bgm_registration_ready` meldet die Anmeldung, `bgm_control_ready` die aktuelle
Verfügbarkeit der CAN-Steuerung. Verbinden allein löst keine Übernahme aus.

Optional steht ein [abgesicherter DTLS/UDP-Transport](UDP.de.md) zur Verfügung.
TLS/TCP bleibt die voreingestellte und am Rollstuhl geprüfte Variante.

## Installation und Betrieb

Python mit `ssl.HAS_PSK` wird benötigt (auf nadhh: Python 3.15).
Nur das frühere direkte CAN-Werkzeug `qt_attendant_can_legacy` vor dem Gateway beenden;
die neue Linux-BGM verwendet ausschließlich BLE und kann parallel laufen. can0 muss bereits mit 125 kBit/s eingerichtet sein.

```bash
cd /home/juergen/Projects/dfreernet
install -Dm644 rnetbridge/host/rnetbridge-gateway.service ~/.config/systemd/user/rnetbridge-gateway.service
systemctl --user daemon-reload
systemctl --user start rnetbridge-gateway
journalctl --user -u rnetbridge-gateway -f
```

Der mitgelieferte Dienst bindet an `192.168.77.3:39020` auf nadhh.
Für andere Installationen Adresse und Projektpfad in der Unit anpassen.
Der Dienst wird nicht automatisch beim Login gestartet. Optional dafür
`systemctl --user enable rnetbridge-gateway` ausführen, sofern kein Legacy-CAN-Werkzeug parallel automatisch gestartet wird.

Private Dateien (ignoriert, nicht veröffentlichen):

- `private/gateway.key`: 64 Hex-Zeichen, Dateirechte 0600; denselben PSK in menuconfig eintragen.
- `private/enrollment.json`: vorhandenes Linux-BGM-Profil, ebenfalls 0600.
- `sdkconfig`: lokale WLAN-, BLE- und Gateway-Zugangsdaten.

Für eine neue Installation einmalig einen PSK erzeugen:

```bash
mkdir -p rnetbridge/private
(umask 077; openssl rand -hex 32 > rnetbridge/private/gateway.key)
install -m600 ~/.config/LocalRNet/qt_attendant/enrollment.json rnetbridge/private/enrollment.json
```

Bestehende Schlüssel nicht überschreiben. Das Profil wird beim Build validiert
und in `main/enrollment_profile.generated.hpp` umgewandelt; auch diese Datei
wird nicht eingecheckt.

```bash
source ~/.espressif/tools/activate_idf_v6.1.1.sh
cd rnetbridge
idf.py menuconfig
# rnetbridge: WLAN client, vorhandene SSID/Passwort, WLAN transport,
# Gateway host/port/key und BGM registration einstellen.
idf.py build
idf.py -p /dev/ttyACM0 flash
```

WLAN benötigt 2,4 GHz. Die Firmware verbindet sich nach einem Abbruch erneut.
Der HTTP-Status ist unter `http://<ESP32-IP>/api/status` erreichbar.
Die lokale ESP32-Adresse ist derzeit `192.168.77.26` (DHCP).
`transport_connected` zeigt die authentifizierte Verbindung,
`registration_status` den Ablauf und `bgm_registration_ready` die geprüfte Anmeldung.
Die USB-Konsole nutzt USB Serial/JTAG.

## Prüfung

```bash
python3 tests/rnetbridge_gateway_test.py
g++ -std=c++17 -Wall -Wextra -Werror tests/rnetbridge_registration_test.cpp rnetbridge/core/registration.cpp -o /tmp/rnetbridge-registration-test
/tmp/rnetbridge-registration-test
```

Die Tests prüfen TLS-Weiterleitung in beide Richtungen, RTR/Extended-Flags,
ungültige Frames, den Link-Watchdog sowie Einschaltregistrierung,
Wiederanmeldung, Kollision und Verbindungsabbruch. Das private Profil muss
vorher durch einen Firmware-Build erzeugt worden sein.

[Protokoll der Inbetriebnahme und Grenzen](VALIDATION.md).

## Bluetooth Low Energy

ESP-IDF/NimBLE stellt den Gerätenamen **rnetbridge** bereit. BLE und WLAN laufen
parallel. `Enable BGM BLE service and CAN telemetry` im rnetbridge-Menü schaltet
den Dienst ein oder aus. Die Standardkonfiguration aktiviert Bluetooth mit
NimBLE und persistenter Speicherung der Kopplungen in NVS.

Für eine gemeinsame lokale Installation den Linux-BGM-Schlüssel (32 Hex-Zeichen)
unter **Existing BGM key** in `idf.py menuconfig` eintragen. Der Wert wird aus
`~/.config/LocalRNet/qt_attendant/ble-key` übernommen und in der ignorierten
lokalen `sdkconfig` gespeichert. Beim Start ersetzt der konfigurierte Schlüssel
auch einen abweichenden alten NVS-Schlüssel. Die Firmware enthält diesen
Schlüssel und ist für die private Installation bestimmt.

Die erste Kopplung verlangt den sechsstelligen Passcode aus der USB-Konsole.
Zusätzlich nutzt die BGM-App das vorhandene Challenge-/HMAC-SHA256-Protokoll aus
`../qt_attendant/ble_protocol.cpp`. Bei leerer Schlüsselvorgabe erzeugt die Firmware beim ersten Start einen
zufälligen 16-Byte-Schlüssel, speichert ihn in NVS und gibt ihn einmalig als
32 Hex-Zeichen auf USB aus. Diesen Schlüssel für die BGM-App sichern und dort
hinterlegen. Der Schlüssel wird bei späteren Neustarts wiederverwendet.
Die Merkmale ab 3002 verlangen verschlüsselte und authentifizierte Kopplung.
Status, Metadaten und Telemetrie verlangen zusätzlich die BGM-Authentifizierung.
Nach drei falschen HMACs wird die Verbindung beendet. Befehle werden auf
Sequenznummer, Sitzungsgeneration und ein Zeitfenster von 200 ms geprüft.

Service-UUID `32189cc0-67e2-4e1b-b743-13f88ba83000`. Alle Merkmale verwenden
denselben UUID-Präfix und die folgenden letzten vier Hex-Zeichen.

| Ende | Zugriff | Inhalt |
| --- | --- | --- |
| 3001 | Lesen | 16-Byte-Challenge |
| 3002 | Lesen/Schreiben | BGM-Authentifizierung und Servernachweis |
| 3003 | Schreiben | Signierte BGM-Befehle |
| 3004 | Lesen/Notify | Vorhandenes BGM-Statusformat, 20 Bytes, alle 50 ms |
| 3005 | Lesen/Notify | BGM-Metadaten als geordnete 20-Byte-Fragmente |
| 3006 | Lesen/Notify | Letzter empfangener CAN-Frame im RNC1-Format |
| 3007 | Lesen/Notify | Brückenstatus, 20 Bytes, Notify jede Sekunde |

Die Statusflags Enabled, Owned, Held und Remote spiegeln den geprüften CAN-
und BLE-Zustand wider. Übernahme, Rückgabe, Modus und Geschwindigkeit laufen
über die bestätigten CAN-Handshakes. Seitentasten sind auf die gespeicherten
Zuordnungen und unterstützte Funktionen beschränkt. Rohe CAN-Sendebefehle
werden über BLE nicht angeboten. Bei der Erstkopplung den Passkey aus USB verwenden.

CAN-Notify überträgt höchstens den letzten Frame je 50-ms-Intervall. Der vollständige CAN-Verkehr läuft über den TLS-Gateway. Vor dem ersten CAN-Frame liefert
ein Lesezugriff auf 3006 einen ATT-Fehler. Merkmalswert 3005 wird durch
Benachrichtigungen geliefert; sein direkter Lesewert ist leer.

Brückenstatus 3007 verwendet Little Endian. Byte 0 ist Version 1, Byte 1 Bit 0
zeigt eine aktive CAN-Transportverbindung, Byte 2 ist Kanal 1 und Byte 3 ist
0 bei Verbindung beziehungsweise 255 bei getrennter Verbindung. Bytes 4–7 enthalten den Empfangszähler, 8–11 die
Verlustanzahl und 12–19 die Laufzeit in Millisekunden.


## Hardware-Unterlagen

[Waveshare](https://docs.waveshare.com/ESP32-S3-CAN-2CH)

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

Die optionale UDP-Variante ist separat beschrieben: [DTLS/UDP](UDP.de.md).

Die gespeicherte UI-Konfiguration lässt sich mit `python3 rnetbridge/tools/import_ui_config.py` aus dem passenden Linux-Cache übernehmen. Ihr Fingerprint wird bei jedem Firmware-Build gegen das Registrierungsprofil geprüft.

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
