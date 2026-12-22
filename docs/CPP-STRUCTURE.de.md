# C++-Struktur und API-Dokumentation

Der Umbau auf `devel` geht von v2.0.2 aus. Er verändert Dateiaufteilung und
Kompilierungsgrenzen; Dokumentformate, CAN-Zustandsautomaten, BLE-Datenformat und
Bedienoberfläche bleiben erhalten.

## Kompilierungsgrenzen

Jede eigenständige Klasse und Datenstruktur besitzt genau eine `Klassenname.h`
und eine `Klassenname.cpp`. Der Header enthält Schnittstelle und Vertrag, die
Implementierungsdatei die handgeschriebenen Methodendefinitionen dieser Klasse.
Bei reinen Aggregaten enthält die `.cpp` bewusst nur den eigenen Header:
Es gibt keine Methoden auszulagern. Die explizite Einheit hält die Projektstruktur
einheitlich und bietet Platz für spätere Implementierungen.

| Verzeichnis | Verantwortung |
| --- | --- |
| `src/document` | Archivprimitive, Dokumente, Speicherlayouts und Werte |
| `src/catalog` | Parameterdefinitionen, Speicherzuordnung und Katalogdecoder |
| `src/pe` | PE-Sektionen, Importe und Ressourcen |
| `src/can` | Transportschnittstellen und begrenzte Repository-Zugriffe |
| `src/qt` | Editorfenster, Modelle, Widgets und Desktopdienste |
| `qt_attendant` | Linux-BGM-Anmeldung, Steuerung, Sitzfunktionen und Darstellung |
| `qt_attendant/ble` | BLE-Befehle, Status, Sitzungsprüfung und Fragmentzusammenbau |
| `qt_bgm_remote` | BLE-Client und Fernbedienungsfenster |
| `qt_iredit` | IR-Menümodell, Serialisierung und Editor |
| `wine/common` | ABI-Nachrichtenklassen und Streamformatierung |
| `wine/ftd2xx/internal/ftd2xx` | Adapterzustände je Gerät und Plattformanbindung |
| `tests/internal` | Einzelne Test-Fixtures und simulierte Gegenstellen |

`internal/<Vorgang>` bündelt private Klassen eines Vorgangs. `types.h` enthält
nur Aliase, Konstanten und Vorwärtsdeklarationen; `functions.h` deklariert
zusammengehörige interne freie Funktionen. Deren Definitionen bleiben in einer
fachlichen Implementierungsdatei, statt in jede Klassendatei kopiert zu werden.
Klassenheader binden ihre unmittelbar benötigten Werttypen ein. Geliehene
Objekte und deren Lebensdauer sind ausdrücklich dokumentiert.

Die Repository-Leseprüfung ist eine kleine gemeinsame CMake-Bibliothek. BGM und
Dokumentwerkzeuge verwenden dieselbe Prüfung ohne gegenseitige GUI-Abhängigkeit.
Tests teilen explizite Fixture-Einheiten, statt andere `.cpp`-Dateien einzubinden.
Der Konfigurationstest kompiliert den CLI-Einstieg als Objektziel mit umbenanntem
Einstiegspunkt und simulierten Transporten; er öffnet keinen Hardware-CAN-Bus.

## Notwendige Header- und Lebensdauerausnahmen

- Templates einschließlich der booleschen USB-Nachrichtenspezialisierungen bleiben
  bei ihrem primären Template, damit jede Übersetzungseinheit korrekt instanziiert.
- `constexpr`-Funktionen und Übersetzungszeitkonstanten bleiben für konstante
  Auswertung sichtbar. Gewöhnliche Funktionen mit lokalen Konstanten gehören in `.cpp`.
- Verschachtelte Typen wie Tabellenzellen, UI-Bindungen und Startdatensätze gehören
  ihrer Klasse und sind keine eigenständigen Klassen.
- Funktionslokale Zeichen-/Mitschnittdatensätze (`IcsAxis`, `Vector`, `Frame`,
  `Task`) bleiben am Einsatzort; sie haben keine eigene Schnittstelle oder Lebensdauer.
- Qt-Signale und geerbte Konstruktoren erzeugen Qt beziehungsweise C++; dafür
  werden keine doppelten handgeschriebenen Implementierungen angelegt.
- Der FTD2XX-Adapter behält den für seine bestehenden C-Callbacks benötigten
  Prozesszustand. Die Signalbehandlung behält ihren Signalhandler-Deskriptor.
  Diese Lebensdauern sind dokumentiert; es entsteht kein neues globales
  Steuerungsmodell. Gemeinsamen Testzustand verwendet der Fixture-Treiber seriell.

## Build und Prüfung

```bash
cmake --preset RELEASE
cmake --build --preset RELEASE
ctest --preset RELEASE
cmake --build build/RELEASE --target check_cpp_structure
```

`check_cpp_structure` erzeugt zuerst Doxygen, prüft das Warnungsprotokoll und
kontrolliert die XML-Quellorte: passende Klassen-/Headernamen, eine Klasse je
Datei, zugehörige Implementierungsdatei und Ort der Methodendefinitionen.
Die API liegt in `build/doxygen/html/index.html`; generierte Dokumentation wird
nicht versioniert. Das Ziel benötigt Doxygen ab 1.9 und Python 3. D-Bus-Tests
benötigen lokale Sockets für `dbus-run-session`.

Linux-BGM und BLE-Client lassen sich weiterhin einzeln über ihre CMake-Projekte
bauen. Der Windows-Adapter hat einen getrennten PE32-Cross-Build:

```bash
cmake -S wine -B build/wine/mingw32 -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/wine/cmake/mingw32.cmake"
cmake --build build/wine/mingw32
```

Vor jedem Commit Dokumentationen, Screenshots und Bildlinks beider Sprachen
prüfen. Vor einem Push Builds, Tests und Doxygen ausführen und neue Warnungen
beheben. Dieser Umbau installiert keine Programme, flasht keine Geräte und
führt keine Fahrtests aus.

## Prüfergebnis des Umbaus

Geprüft am 22. Dezember 2026: Der native Debug-Gesamtbuild und alle 33 CTest-Tests
sind erfolgreich. Linux-BGM und BLE-Client bauen auch als eigenständige Projekte.
Die Strukturprüfung erfasst 160 eigenständige Klassen und
Datenstrukturen sowie 1.213 Methodendefinitionen; Doxygen meldet keine Warnungen.
Der PE32-Cross-Build des Windows-Adapters ist erfolgreich; ein Windows-/Wine-
Laufzeittest gehört nicht zu diesem Prüflauf. Die Übersetzung bleibt nach dem
Anpassen ihrer Quellverweise binär identisch. Alle 294 lokalen Markdown-Links
sind gültig. Die vorhandenen Bilder bleiben passend, da die Darstellung
unverändert ist.
