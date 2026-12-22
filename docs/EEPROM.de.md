# CJSM2 EEPROM und ROM lesen und dekodieren

[English](EEPROM.md) | [Deutsch](EEPROM.de.md)

Der lokal untersuchte JSM/CJSM2 lässt EEPROM-Lesezugriffe über das R-net Parameter Object Protocol (POP) zu. Der 4.096-Byte-Bereich `0x0000–0x0FFF` wurde zweimal aus dem CJSM2 gelesen und gegen die aufgezeichneten CAN-Antworten geprüft. Teile seiner Gerätekennung, des IR-Menüs und des Netzwerk-Anmeldestatus lassen sich dekodieren. Die gesamte EEPROM-Größe und der Speicherort der Displaygrafiken bleiben unbekannt. Die ROM-Lesezeiger-Anfrage an denselben CJSM2 wurde abgelehnt.

Diese Befunde beschreiben ein am 29.11.2026 untersuchtes lokales System. Offsets und Deutungen bilden keine allgemeingültige CJSM2-Spezifikation. Zugehörige Dumps, Mitschnitte, Kennungen und Anmeldebytes bleiben privat im ignorierten Verzeichnis `analysis/cjsm2/`. Diese Dokumentation verwendet Feldnamen und Platzhalter anstelle der vollständigen Gerätekennungen.

## Speicherarten und Adressräume

| Daten | Zugriff oder Darstellung | Bedeutung |
| --- | --- | --- |
| CJSM2-EEPROM | POP-Speicherobjekte, siehe unten | Rohbytes aus dem adressierten JSM |
| Controller-Konfigurationsrepository | [`CanRepositoryReader`](../src/can/CanRepositoryReader.cpp), `.R-net`-Dateien | Versionierte Dateien mit eigenen Layout-Headern, Abschnitten und Prüfsummen |
| CJSM2-ROM | Gesonderte POP-Speicherklasse am CJSM2 | Versuchter Firmware-/Ressourcenzugriff; der CJSM2 lieferte keine ROM-Bytes |

Ein Repository-Offset ist weder eine EEPROM-Adresse noch eine MCU-Flash-Adresse. Beispielsweise liegt die Bluetooth-Auswahl `Screen Graphic` laut Katalog als Ein-Byte-Aufzählung in Repository-Datei `0x00010006`, Version 22. Der Mouse-1-Wert liegt im untersuchten Repository-Layout am Payload-Offset `0x3D`. Daraus folgt **kein** Bildspeicherort und auch keine Zuordnung desselben Parameters zur rohen EEPROM-Adresse `0x003D`.

Das gewöhnliche **Controller lesen** der Oberfläche verwendet das Konfigurationsrepository. Der begrenzte Rohspeicher-Lesehelfer dieser Untersuchung ist ein lokales Analysewerkzeug; eine allgemeine EEPROM-/ROM-Dump-Funktion wurde nicht in die Anwendung eingebaut.

## Voraussetzungen für physisches Lesen

Die [Anleitung zum Anschluss und zur galvanischen Trennung](../README.de.md#rollstuhl-mit-pc-oder-raspberry-pi-verbinden) beachten. Physischer Controllerzugriff verlangt ausdrückliche Freigabe und einen stationären Rollstuhl. Auch ein Lesezugriff sendet CAN-Anfragen und verändert einen flüchtigen Speicherzeiger, obwohl er keine EEPROM-Inhalte programmiert.

Die untersuchte Verbindung verwendete klassisches CAN mit **125.000 bit/s** auf `can0`. Vor Speicherzugriffen die aktuelle Knotenzuordnung feststellen. Derselbe JSM wechselte bei der BGM-Anmeldung von Knoten 0 auf Knoten 1; eine fest angenommene Knotennummer hätte den falschen Platz adressiert oder zu einem Timeout geführt.

Der lokale Helfer:

- Beobachtete eine Sekunde lang den Bus und verlangte mindestens drei neutrale Joystick-Frames. Eine Auslenkung beendete den Versuch. Diese zusätzliche Eingabeprüfung beweist nicht, dass der Rollstuhl physisch stillsteht.
- Brach bei einer anderen Programmer-Anfrage auf CAN-ID `0x78F` ab. Das erkennt nicht jeden möglichen Client und koordiniert keinen gemeinsam verwendeten Speicherzeiger; gleichzeitige Programmer und Konfigurationsleser vermeiden.
- Bestätigte vor dem Lesen Produkt-ID `2` für JSM. Danach wurden die gespeicherten Seriennummer-Bytes mit dem passiven `0x00E`-Heartbeat und dem früheren Dump verglichen, um dasselbe Gerät zu bestätigen.
- Verwendete eine feste Positivliste für Anfragen, 500 ms Antwortfrist und 3 ms Pause nach jedem Vier-Byte-Lesezugriff. Die erste Ablehnung, Zeitüberschreitung oder beobachtete Joystick-Auslenkung beendete den Versuch ohne automatischen Wiederholungsversuch.
- Las höchstens 4 KiB pro Aufruf. Es wurden keine EEPROM-Datenschreib-, Konfigurationsabschluss-, Bewegungs-, Reset-, Unlock- oder Flash-Programmierbefehle gesendet.

Bei der BGM-Emulation muss das [Original-Begleitmodul abgeklemmt bleiben](../qt_attendant/README.de.md). Diese Betriebsbedingung ist von der passiven Auswertung gespeicherter Mitschnitte zu unterscheiden.

## POP-Protokoll für Speicherlesezugriffe

Die Bildung der Speicherobjekte wurde gegen die lokal installierte originale `DongleInterface.dll` geprüft. Die DLL dient als Referenz für die über CAN an den CJSM2 gesendeten Anfragen. Ihr `ReadData`-/`QuickUpload`-Pfad verwendet eine Speicherklasse mit einem Objekt-Offset. Diese Details gelten für die untersuchte Implementierung und wurden nicht aus der älteren LEDJSM-ROM-Speicherkarte übernommen.

| Objekt | CJSM2-EEPROM | CJSM2-ROM | Hier verwendete Operation |
| --- | --- | --- | --- |
| Location | `0x000100` | `0x000130` | Flüchtigen Lesezeiger setzen |
| Byte-Upload | `0x000102` | `0x000132` | Durch DLL-Zuordnung definiert; für den erfolgreichen Dump nicht verwendet |
| DWORD-Upload | `0x000104` | `0x000134` | Vier Bytes lesen; EEPROM erfolgreich, ROM erreichte diesen Schritt nicht |

Die Location-Operation verwendet einen POP-Download-Transfercode zur Auswahl des Lesezeigers. Sie schreibt keine EEPROM-Daten. Sie darf nicht durch ein Datenschreibobjekt ersetzt werden; andere Download-Operationen sind dadurch nicht ebenfalls unbedenklich.

Für Zielknoten `n` lautet die CAN-ID der Programmer-Anfrage `0x78F`. Jede Anfrage enthält acht Nutzdatenbytes:

| Bytes | Lesezeiger setzen | Vier Bytes hochladen |
| --- | --- | --- |
| `0` | `0x20 \| n` | `0x40 \| n` |
| `1–3` | Location-ODI, 24 Bit Little Endian | DWORD-ODI, 24 Bit Little Endian |
| `4–7` | Byte-Adresse, 32 Bit Little Endian | Null |

Antworten verwenden die Standard-CAN-ID `0x790 + n`, wiederholen die drei ODI-Bytes und enthalten:

| Antwortbyte 0 | Bedeutung in diesem Leseablauf |
| --- | --- |
| `0x4F` | Auswahl des Lesezeigers bestätigt |
| `0x2F` | Upload-Antwort; Bytes `4–7` enthalten die vier rohen EEPROM-Bytes |
| `0xCF` | Ablehnung; Bytes `4–7` enthalten den Fehlercode als Little Endian |

Eine unerwartete Antwort ist kein Datenblock. Absender, ODI, Transfercode, Länge und Frist vor dem Anhängen von Bytes prüfen. Ein DWORD wird in der Reihenfolge der Nutzdaten übernommen; seine vier Bytes beim Erzeugen des Abbilds nicht umdrehen. Der Versuch wählte jede Adresse ausdrücklich vor dem Lesen und setzte keine automatische Zeigererhöhung voraus.

Der erfolgreiche 4-KiB-Lesezugriff benötigte 2.049 ausgehende Frames: eine Produkt-ID-Abfrage und 1.024 Paare aus Zeigerauswahl und Upload. Es erfolgten keine Repository-Übernahme, Modulanmeldung, Kontrollübernahme oder Parameterschreiboperation.

## Geräteidentifikation

Die untersuchten Metadatenabfragen verwendeten Upload-Transfercode `0x40 | n` und einen Nullwert:

| ODI | Aus der Original-DLL belegte Bedeutung | Lokales Ergebnis |
| --- | --- | --- |
| `0xC0` | Produktfamilie | `0` |
| `0xC7` | Produkt-ID | `2`, JSM |
| `0xC4` | Softwareversionswort | `0x020A`; als Rohwort erhalten |

Produkt-ID `2` kennzeichnet die JSM-Klasse; sie belegt nicht unabhängig jede CJSM2-Hardwareversion. Knotenzuordnung und Produktkennung sind unterschiedliche Felder. Erstere kann sich beim Einschalten und bei einer Geräteanmeldung ändern.

## Dekodierte EEPROM-Bereiche

Alle folgenden Offsets sind nullbasierte Roh-EEPROM-Adressen im untersuchten 4-KiB-Abbild. **Exakte Übereinstimmung** bedeutet einen Byte-Abgleich mit einer unabhängig aufgezeichneten Quelle. **Abgeleitet** bedeutet, dass die Struktur zu Mitschnitten oder Referenzdatei passt, aber nicht im CJSM2-Firmwarecode bestätigt wurde. **Unbekannte** Felder bleiben als Rohbytes ohne Bedeutungszuweisung erhalten.

| Offset oder Bereich | Interpretation | Beleg und Grenze |
| --- | --- | --- |
| `0x0002–0x0009` | Acht Kennungs-/Seriennummer-Bytes | Exakte Übereinstimmung mit passivem `0x00E`-Heartbeat; zwischen den vollständigen Lesezugriffen unverändert |
| `0x0028–0x00C7` | Vierzig Paare von `uint16` Little Endian | Beide Spalten steigen streng an: erstes Paar `(0,195)`, letztes `(16000,745)`; Einheiten, Zweck und tatsächliche Tabellengrenze unbekannt |
| `0x0100–0x012F` | Achtundvierzig ASCII-Hexzeichen | Plausibel vier MAC-artige Adressfelder mit je zwölf Zeichen; Bluetooth-Bezug abgeleitet, kein vollständig belegtes Pairing-Datensatzformat |
| `0x01A8–0x01C3` | Bereich mit Netzwerk-/Anmeldungsbezug | Vergleich siehe unten; Gesamtformat und Blockgrenze bleiben offen |
| `0x0216–0x0255` | Acht vermutete IR-Menüdatensätze zu je acht Bytes | Namen, Elternindizes und Ordnerbits passen zu einer gesonderten lokalen `.RnIR3`-Datei |
| `0x0A06–0x0A07` | Little-Endian-Wert `9` | Abgeleitete Anzahl von acht Textanfängen und einer Endgrenze |
| `0x0A08–0x0A09` | Unbekanntes Wort | Prüfsummenbedeutung nicht nachgewiesen |
| `0x0A0A–0x0A12` | Neun Textgrenzen zu je einem Byte | Begrenzen acht Namen im lokalen Textpool; alle Namen stimmen mit der `.RnIR3`-Referenz überein |
| `0x0B0E–0x0B28` | IR-Menütextpool | In dieser lokalen Konfiguration ein Gerät/Ordner und sieben Befehle; Inhalte werden nicht mitgeliefert |

Auf die vierzig monotonen Wertepaare folgen die Wörter `18000, 1, 1, 0`. Diese werden nicht stillschweigend als weitere Punkte derselben Kurve behandelt. Ein Bezug zu Joystickkalibrierung, Temperatur, Ton oder Geschwindigkeit ist nicht nachgewiesen.

Im ersten Abbild waren 3.577 von 4.096 Bytes `0xFF` (87,33 %). Das beschreibt die Byteverteilung, beweist aber weder ungenutzten Speicher für jedes `0xFF`-Feld noch ein EEPROM-Ende bei `0x0FFF`.

### Interpretation der IR-Menüdatensätze

Für jeden vermuteten Datensatz bei `0x0216 + 8 × index`:

| Relatives Byte | Interpretation |
| --- | --- |
| `0` | Rohe Flags; Bit `0x40` passt zum Ordnereintrag |
| `1` | Elternreferenz; stimmt mit der lokalen Referenzdatei überein |
| `2` | Textindex; passt zum zugehörigen indizierten Namen |
| `3` | Unbekannt |
| `4` | Vermuteter Signalindex: `0–6` für die sieben Befehle, `0xFF` für den Ordner |
| `5–7` | Unbekannt |

Die nativen EEPROM-Flags unterscheiden sich von der Pronto-`.RnIR3`-Darstellung; ein Kopieren der Flags zwischen den Formaten ist nicht begründet. Keine der sieben vollständigen Signal-Bytefolgen aus der gesonderten Referenzdatei kam wortgleich im 4-KiB-Dump vor. Die Offline-Dekodierung übernahm diese Referenzsignale nicht in das EEPROM-Ergebnis. Signalfolgen könnten in einem anderen Bereich oder anders kodiert liegen; dieser Ausschnitt klärt das nicht.

## Vergleich der BGM-Anmeldung

Der Benutzer ordnete den zweiten erfolgreichen Lesezugriff dem Zustand mit angemeldetem BGM zu. Beide Abbilder enthalten dieselbe JSM-Seriennummer. Achtzehn Bytes unterscheiden sich in sechs zusammenhängenden Bereichen:

`0x00D5`, `0x00DD–0x00DE`, `0x01A8–0x01AB`, `0x01AE`, `0x01B6–0x01BD`, `0x01BF–0x01C0`.

| Offset | Vorher → BGM angemeldet | Interpretation |
| --- | --- | --- |
| `0x01A8–0x01A9` | Verändertes Wort | Unbekannt; kein bestätigter Prüfsummenalgorithmus |
| `0x01AA` | `0 → 1` | Eigener JSM-Slot; durch Produkt-ID-Abfragen und kennungstragende Startframes gestützt |
| `0x01AB` | `4 → 5` | Abgeleitete Netzwerk-Modulzahl; entspricht vier/fünf Kennungsslots in zusammenhängenden Startblöcken |
| `0x01AE` | `2 → 3` | Power-Modul-Slot; durch Produkt-ID `1` gestützt |
| `0x01B6–0x01BD` | Acht veränderte Bytes | Exakte Übereinstimmung mit den Netzwerk-Anmeldebytes in Startframes `F062` |
| `0x01BF` | `1 → 2` | Slot des Moduls mit Produkt-ID `15`; kein zusätzlicher Gerätetyp angenommen |
| `0x01C0–0x01C1` | Little-Endian-Wörter `0xFEEA → 0xFEE6` | Exakte Übereinstimmung mit Bytes `4–5` des JSM-Frames `F061`; das hohe Byte blieb unverändert |

Vor der Anmeldung enthielt der zugehörige `F060`-Block Slots `0–3`, mit BGM Slots `0–4`, darunter BGM auf Slot 0 und JSM auf Slot 1. Die BGM-Kennung stammt aus diesem Mitschnitt und dem privaten Anmeldeprofil. Ihre vollständige Acht-Byte-Kennung wurde **nicht** wortgleich in einem der beiden EEPROM-Abbilder gefunden; ihr wird kein erfundener EEPROM-Seriennummer-Offset zugewiesen.

Die acht Bytes bei `0x01B6` stimmten innerhalb jedes zugehörigen Startblocks mit den `1ECsF062`-Nutzdaten **aller** teilnehmenden Module überein; `s` bezeichnet den Slot. Der zweite Wert entsprach außerdem `announcement_keys` im privaten BGM-Profil. Es handelt sich um gemeinsame Netzwerk-Anmeldebytes, nicht um die BGM-Seriennummer oder eine vollständig dekodierte BGM-Konfiguration. Die zugehörige Verwendung steht in [`module_enrollment.cpp`](../qt_attendant/ModuleEnrollment.cpp).

Das Wort bei `0x01C0` entsprach in beiden Blöcken den Bytes `4–5` des JSM-Frames `1ECsF061`. Die Bezeichnung als CRC, Versionszähler oder Prüfsumme würde einen Beleg für den Algorithmus voraussetzen. Das erste Wort bei `0x01A8`, die Änderungen bei `0x00D5`/`0x00DD–0x00DE` und weitere Rohfelder bleiben unbestimmt.

Unverändert waren Seriennummer, MAC-artiges Feld, vierzig Wertepaare, IR-Menüdatensätze, Textindex und Textpool. Der Vergleich belegt Änderungen im gelesenen 4-KiB-Bereich, nicht den Inhalt des eigenen BGM-EEPROMs oder sämtliche Anmeldungsfolgen an anderer Stelle im System.

Der optionale Pfad `resume_reference.verify_jsm_registration` verwendet diese Anmeldeanker beim App-Neustart: JSM-Produkt-ID 2, eigener Slot, Modulzahl, PM-/Vendor-Slots und Netzwerk-Anmeldebytes. Er liest ausschließlich `0x01A8–0x01C3` nach strikter Prüfung der Gerätekennungen, BGM-Flags und Profil 8. Unbekannte Wörter bleiben unbestimmt. Die zwei undekodierten POP-Werte können sich ändern; bisherige Profile vergleichen sie strikt, während das neue Profil stattdessen den unabhängigen EEPROM-Nachweis verlangt. Siehe [BGM-Wiederaufnahme](../qt_attendant/README.de.md).

## ROM-Versuch am CJSM2

Am selben lokal identifizierten JSM beantwortete die Auswahl des ROM-Lesezeigerobjekts `0x000130` für Adresse null die Anfrage mit `CF 30 01 00 20 00 00 00`. Dies ist Ablehnungscode `0x20` (32). Der Versuch stoppte unmittelbar vor einem ROM-Daten-Upload: **Null ROM-Bytes** wurden gelesen.

Ein erneuter Versuch nach frischer Geräteidentifikation am inzwischen zugeordneten Knoten 1 lieferte dieselbe Ablehnung und ebenfalls keine ROM-Bytes. Damit wurde auch die aktuelle Knotenadresse geprüft; die geänderte Zuordnung erklärt die Ablehnung nicht.

Diese Antwort unterscheidet nicht zwischen einem nicht unterstützten Objekt, einer Zugriffsbeschränkung oder einem anderen benötigten Servicezugang. Es folgten weder Reset, Unlock, Löschen, Durchsuchen alternativer Adressen noch Flashbefehle. Erfolgreiches EEPROM-Lesen belegt keine ROM-Lesbarkeit und keinen Speicherort der Displaygrafiken.

## Grafiken und Katalogauswahl

Im untersuchten EEPROM-Bereich wurde keine PNG-, JPEG-, GIF-, BMP-, TIFF- oder WebP-Signatur gefunden. Eine gesonderte Suche in 27 PCAP-/PCAPNG-Mitschnitten und einem Wireshark-Textauszug erfasste 420.445 CAN-Frames und fand keine dekodierbare Standardbilddatei, auch beim Prüfen zusammengesetzter POP-Blockkandidaten. Ein künstlich über CAN-Framegrenzen fragmentiertes PNG wurde als Positivkontrolle korrekt wiederhergestellt. Die POP-Sequenzzusammensetzung dieser Suche prüfte keine Transfer-CRCs; heuristisches Verketten beweist keine tatsächliche Übertragung.

Das schließt Rohpixel, proprietäre Kompression oder Ressourcen außerhalb des gelesenen Bereichs nicht aus. Für eine Bildtabellenanalyse lag kein CJSM2-Firmwareabbild vor. LEDJSM-/BTMouse-Speicherkarten dürfen nicht auf diesen CJSM2-Dump übertragen werden.

Der geprüfte Katalog beschreibt eine Grafik**auswahl**, unabhängig vom Pixelspeicher:

- `Screen Graphic`: Ein-Byte-Auswahl `0 = Computer`, `1 = Phone`, `2 = Tablet`. PIDs `2561/2562/2563/3035` haben Abschnittsoffsets `51/52/53/65` in Repository `0x00010006`, Version 22. Mit dem untersuchten Zehn-Byte-Header ergeben sich Payload-Offsets `61/62/63/75`.
- `FN_ICON_*`: 171 Funktionssymbolparameter, je ein Byte mit Zahlenbereich `0–255`. Der Symbolsuffix bezeichnet die zuweisbare Funktion, keinen belegten Bitmapindex. Der aktuelle Katalog enthält für diese Parameter keine bestätigte Storage-Item-Zuordnung.
- ICS Seat Icon Display Order: Editor-Auswahl Off (`0`) und Positionen `1–16`. Sie bestimmt Reihenfolge/Sichtbarkeit, keine Pixeladressen. Beispielsweise liegen PIDs `2020/2021` bei Abschnittsoffsets `6/7` in Repository `0x01025003`, Version 2; untersuchte Payload-Offsets `14/15`.
- Der [Sitzauswahl-Decoder](../qt_attendant/SeatingSelection.cpp) verarbeitet logische Funktionsselektoren `0x20–0x2F` in vollständigen `0x0C180400/401`-Blöcken. Diese Selektoren sind keine belegten Bitmap-Offsets. Andere Mitschnitte enthalten andere Quell-/Slot-IDs.

Das [CJSM2-Handbuch SK81302-04](https://amylior.com/wp-content/uploads/bsk-pdf-manager/SK81302-04-R-net_CJSM2-manual-1.pdf), Seiten 58, 76 und 80, beschreibt konfigurierbare Bildschirmsymbole. Es belegt weder deren binäres Speicherformat noch Flash-Adressen.

## Lokale Belege und Reproduzierbarkeit

Die folgenden Pfade bezeichnen **lokale ignorierte Artefakte**, keine installierten oder verteilten Befehle. Sie benötigen die Originaldaten und -software des Besitzers. Dekodierung und Vergleich erfolgen offline und öffnen keine CAN-Sockets:

| Lokaler Pfad unter `analysis/cjsm2/` | Zweck |
| --- | --- |
| `eeprom-attempt/jsm-eeprom-4k-01/` | Erstes vollständiges Abbild, CAN-Protokoll und Prüfung |
| `eeprom-attempt/jsm-eeprom-4k-02/` | Fehlgeschlagene Kennungsabfrage am früheren Knoten; kein EEPROM-Abbild |
| `eeprom-attempt/metadata-01/`, `metadata-02/` | Unabhängige Knoten-/Produktmetadaten vorher und nachher |
| `eeprom-attempt/jsm-eeprom-4k-03/` | Zweites vollständiges Abbild, aktuelles CAN-Protokoll und Byte-/Bereichsvergleich |
| `eeprom-attempt/dll-read-evidence.txt` | Disassembly-Ausschnitte und Hash der Original-DLL |
| `eeprom-decoded/` | Kommentierte Bytes, dekodiertes JSON, IR-Referenzvergleich und Wertetabellen-Grafiken |
| `bgm-eeprom/` | Feldzuordnung, zusammenhängende Startblöcke als Belege und BGM-Deutung |
| `rom-attempt/jsm-rom-prefix-01/` | Abgelehnte ROM-Zeigerauswahl und Prüfung |
| `rom-attempt/metadata-retry-01/`, `rom-attempt/jsm-rom-prefix-02/` | Frische Knotenidentifikation und erneute ROM-Ablehnung auf Knoten 1 |
| `capture-images/` | Bericht der Offline-Bildsuche in Mitschnitten |
| `EEPROM-LOCAL.en.txt`, `EEPROM-LOCAL.de.txt` | Vollständige private Falldokumentation mit Quellkennungen, exakten Änderungsbytes und Hashes |

Die ersten 64 Bytes stimmten mit einem gesonderten anfänglichen Lesezugriff überein. Beide 4-KiB-Abbilder wurden unabhängig aus aufgezeichneten Upload-Antworten rekonstruiert; dabei wurden Zeigerreihenfolge und die Positivliste der ausgehenden Anfragen geprüft. Die kommentierte CSV rekonstruiert jedes Byte des ersten Abbilds exakt. Die BGM-Dekodierung verlangt zusammenhängende Kennungs-/Marker-/Anmeldeblöcke, nicht beliebige passende Frames aus unterschiedlichen Einschaltvorgängen.

Beispiel zur **Offline**-Wiederholung im Repository-Hauptverzeichnis, wenn die privaten Artefakte vorhanden sind:

```bash
python3 analysis/cjsm2/eeprom-attempt/compare_reads.py \
  analysis/cjsm2/eeprom-attempt/jsm-eeprom-4k-01/eeprom-0000-0fff.bin \
  analysis/cjsm2/eeprom-attempt/jsm-eeprom-4k-03
MPLCONFIGDIR=/tmp/dfreernet-mpl \
  python3 analysis/cjsm2/eeprom-decoded/decode_eeprom.py
python3 analysis/cjsm2/bgm-eeprom/decode_bgm.py
```

Rohdumps, Pairing-Adressen, vollständige Gerätekennungen, Anmeldebytes, persönliche IR-/Konfigurationsdateien und Mitschnitte bleiben außerhalb von Git. Das Lesen dieser Dokumentation oder ein Offline-Decoder autorisiert keinen neuen physischen Controllerzugriff. Diese Dokumentationsänderung führt keine Controller-Lese- oder -Schreiboperation aus.
