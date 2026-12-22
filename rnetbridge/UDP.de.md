# Abgesicherter UDP-Transport

DTLS/UDP ist eine zusätzliche Auswahl neben TLS/TCP und Direct CAN_1. Die
Registrierung und BGM-Steuerung bleiben auf der rnetbridge; Linux leitet CAN
weiter. Der laufende TLS/TCP-Gateway wird durch einen Build nicht umgestellt.

## Abhängigkeiten und Build

Fedora benötigt CMake, GCC-C++ und OpenSSL-Entwicklungsdateien:

```bash
sudo dnf install cmake gcc-c++ openssl-devel
cmake -S rnetbridge/host -B build/rnetbridge-dtls
cmake --build build/rnetbridge-dtls -j4
build/rnetbridge-dtls/rnetbridge_dtls_gateway --help
```

ESP-IDF 6.1.1 enthält Mbed TLS mit DTLS-Unterstützung; es wird keine zusätzliche
Kryptobibliothek auf dem ESP32 benötigt. In `rnetbridge`:

```bash
source ~/.espressif/tools/activate_idf_v6.1.1.sh
idf.py menuconfig
# rnetbridge → CAN transport → Authenticated WLAN gateway (DTLS/UDP)
# Gateway host: 192.168.77.3; Gateway DTLS port: 39021
# Gateway PSK: vorhandener privater 64-stelliger Hex-Schlüssel
idf.py build
```

Der DTLS-Host muss eine IPv4-Adresse sein. Beide Endpunkte binden denselben
UDP-Port, standardmäßig 39021. Der Gateway akzeptiert nur die konfigurierte
Peer-Adresse; die ESP32-Adresse daher per DHCP reservieren. `--peer` und die
Unit bei einer anderen Adresse anpassen. NAT mit Portübersetzung wird nicht
unterstützt. In der Firewall UDP/39021 ausschließlich für den ESP32 freigeben.
Schlüssel nicht in Befehlsargumenten oder öffentlich versionierten Dateien ablegen.

## Kontrolliert umstellen

Erst den Rollstuhl ausschalten. Dann den bisherigen Gateway stoppen, die
DTLS-Firmware flashen und genau einen Gateway starten. Die gemeinsame exklusive
can0-Sperre verhindert parallelen Betrieb von TCP, UDP und dem Legacy-CAN-BGM.

```bash
systemctl --user stop rnetbridge-gateway
# Im Verzeichnis rnetbridge, nach Auswahl und Build der DTLS-Variante:
idf.py -p /dev/ttyACM0 flash
# Zurück im Projekt-Hauptverzeichnis:
install -Dm644 rnetbridge/host/rnetbridge-dtls-gateway.service ~/.config/systemd/user/rnetbridge-dtls-gateway.service
systemctl --user daemon-reload
systemctl --user start rnetbridge-dtls-gateway
journalctl --user -u rnetbridge-dtls-gateway -f
```

Die Unit wird nicht automatisch aktiviert. R-net erst nach hergestellter
DTLS-Verbindung einschalten und die Registrierung prüfen. Keine automatische
Steuerungsübernahme. Der HTTP-Status meldet `transport: "dtls-udp"` sowie die
bestehenden Registrierungs-/BLE-Zustände. BLE bleibt während der WLAN-Anmeldung
aus; danach muss die App gegebenenfalls neu verbunden werden.

Zum Rückwechsel zuerst ausschalten, DTLS-Dienst stoppen, in menuconfig TLS/TCP
wählen, bauen/flashen und `rnetbridge-gateway` starten. Ein automatischer
Protokoll-Fallback findet nicht statt.

## Protokoll und Fehlerverhalten

- DTLS 1.2, PSK-AES128-GCM-SHA256, 256-Bit-PSK, Identität `rnetbridge`.
  OpenSSL auf Linux und Mbed TLS auf ESP32 übernehmen Verschlüsselung,
  Authentifizierung, Replay-Schutz und Handshake-Wiederholungen.
- Ein fest konfigurierter Peer pro Gateway. Linux verbindet den UDP-Socket vor
  dem DTLS-Handshake mit dessen IP/Port; SocketCAN wird erst nach erfolgreichem
  Handshake und gültigem ersten Heartbeat geöffnet. Session-Resumption ist auf
  dem Gateway deaktiviert. Handshake-Limit: 5 Sekunden.
- Jeder DTLS-Anwendungsdatensatz enthält genau einen 32-Byte-Frame: `RBC3`,
  Typ u8 (1 CAN / 2 Heartbeat / 3 Fehler), Flags u8 (EFF=1, RTR=2), DLC u16,
  CAN-ID u32, monotone Millisekunden u64, Sequenz u32, Nutzdaten 8 Byte.
  Mehrbytezahlen sind Big Endian. TLS/TCP verwendet weiterhin unverändert RBC2.
- Jede Richtung beginnt mit Heartbeat und Sequenz 1. Die erste Nachricht bestimmt
  den relativen Uhrenversatz. Zeitstempel müssen monoton bleiben; zulässiges Alter
  relativ zu diesem Versatz: −50 bis +250 ms. Heartbeats alle 50 ms; nach mehr als
  250 ms ohne gültige Nachricht endet die Sitzung. Uhrensynchronisation ist unnötig.
- Sequenzlücken und umgeordnete Nachrichten beenden die Sitzung. Keine Wiederholung
  von CAN-Anwendungsbefehlen und keine nachträgliche Zustellung aus alten Sitzungen.
  DTLS kann verschlüsselte Duplikate verwerfen; fehlen danach Nachrichten, greift
  spätestens der Watchdog. Ein Sequenzüberlauf verlangt ebenfalls eine neue Sitzung.
- CAN-Fehler, ungültige DLC/Flags/IDs, volle ESP32-Warteschlange oder fehlgeschlagene
  Schreibvorgänge trennen die Verbindung. Keine stillen Frameverluste im Gateway.
  Registration und Steuerung verlieren ihre Freigabe und müssen erneut geprüft werden.
- Der USB-CAN-Treiber `waveusbcan_b` muss `poll_interval_ms=1` verwenden; der
  Gateway verweigert Intervalle außerhalb 1–2 ms. Dauerhaft in
  `/etc/modprobe.d/waveusbcan_b.conf` setzen. UDP beseitigt diese Treiberlatenz nicht.

UDP garantiert keine Zustellung. Bereits ein Paketverlust kann deshalb einen
Verbindungsabbruch und eine erneute Anmeldung verursachen. Es ist keine Zusicherung
niedrigerer Latenz gegenüber TCP; die Variante muss am realen Aufbau geprüft werden.

## Tests und Grenzen

```bash
python3 tests/rnetbridge_dtls_gateway_test.py
cmake --build build/RELEASE --target rnetbridge_datagram_test
ctest --test-dir build/RELEASE --output-on-failure -R '^rnetbridge_datagram$'
```

Die Python-Tests starten echte OpenSSL-DTLS-Verbindungen auf Loopback und einen
übergebenen Unix-Datagramm-Socket als Speicher-CAN. Sie öffnen keinen physischen
CAN-Bus. Geprüft werden beide Richtungen mit EFF/RTR, falscher Schlüssel,
Paketlücke, veraltete Nachricht und Empfangs-Watchdog. Der C++-Test prüft zusätzlich
Reihenfolge, Duplikate, Grenzen und ungültige Frames, auch im Release-Build.

Zusätzlich lässt sich der tatsächliche Firmware-Transport mit derselben Mbed-TLS-
Quelle wie ESP-IDF nativ gegen OpenSSL prüfen. Nur Uhr, Socket-API und die lokale
Testadresse werden angepasst; der Firmware-Transportcode bleibt unverändert:

```bash
python3 rnetbridge/tools/test_dtls_interop.py --mbedtls-source "$IDF_PATH/components/mbedtls/mbedtls"
```

Auch dieser bidirektionale Interoperabilitätstest mit Speicher-CAN ist bestanden.

DTLS-Firmware und Host-Gateway sind gebaut und softwareseitig geprüft. Die
DTLS-Registrierung am Rollstuhl ist noch nicht validiert; die funktionierende
Installation verwendet weiterhin TLS/TCP. Siehe [Validierungsbericht](VALIDATION.md).

Quellen: [ESP-IDF Mbed TLS](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/mbedtls.html),
[OpenSSL DTLS](https://docs.openssl.org/3.5/man7/ossl-guide-tls-introduction/).
