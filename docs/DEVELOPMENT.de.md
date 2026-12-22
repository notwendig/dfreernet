# Entwicklung

[English](DEVELOPMENT.md) | [Deutsch](DEVELOPMENT.de.md)

## Bauen und starten

Die unterstützte Entwicklungsoberfläche ist eine native Linux-Anwendung mit C++17, CMake ab 3.21, Ninja, Python 3, zlib-Entwicklungsdateien und Qt ab 6.10 (Widgets, Sql, DBus, Bluetooth, 3DCore, 3DRender, 3DExtras, LinguistTools sowie Test für Tests). Im Betrieb werden keine zusätzlichen Netzwerkdienste benötigt. Auf dem aktuellen Entwicklungsrechner ist Qt 6.11.3 installiert. Die gemeinsame Desktop-Sitzdarstellung benötigt Qt 3D (`qt6-qt3d-devel` unter Fedora), auch für kopflose Builds.

```bash
scripts/build.sh
scripts/test.sh
scripts/run.sh --language de_DE
```

CMake-Ziel und Programmdateien: `dfreernet`, `build/RELEASE/dfreernet` und `build/DEBUG/dfreernet`. `scripts/build.sh` verwendet standardmäßig RELEASE (`RelWithDebInfo`); `scripts/build.sh DEBUG` verwendet CMake `Debug`. Mit `DFREERNET_BUILD_MODE=DEBUG` nutzen Start-, Test-, Paket- und Python-Integrationsskripte den Debug-Build. Die Skripte verwenden zwei parallele Buildaufträge. Compilerwarnungen sind für native Quelltextziele aktiviert. Bei manuellem CMake-Aufruf dieselben Qt-Module und ein separates Buildverzeichnis verwenden.

In VSCodium das Fenster neu laden und im Projektstatus von CMake Tools das Configure-Preset **DEBUG** oder **RELEASE** wählen. „Build“, „Test“, „Debug“ und „Launch“ verwenden dann das entsprechende `build/`-Verzeichnis.

Native Laufzeitressourcen werden aus geprüften Projektdateien unter `resources/` eingebettet. CMake startet `scripts/embed_resources.py`, das deren feste SHA256-Werte prüft und eine C++-Datei erzeugt. Das Hauptprogramm verlangt die ausdrückliche Zustimmung zur Startwarnung, bevor es die Dokument-/Controlleroberfläche erzeugt. `--quit-after` darf die Warnung für Oberflächenprüfungen ablehnen, aber nicht bestätigen.

## Quelltextübersicht

[PlantUML-Diagramme](diagrams/README.md) (bearbeitbare Quelldateien und SVGs zu Architektur, Steuergeräteprogrammierung, BGM und BLE).

| Ort | Aufgabe |
| --- | --- |
| `src/qt/` | Widgets, Übersetzungen, Einstellungen, typisierte Editoren, Icons, Startwarnung, passiver Heartbeat |
| `src/document.*`, `src/database.*`, `src/values.*` | Dateierhaltung, Kataloglayout, typisierte Wertezuordnung |
| `src/can_reader.*`, `src/can_writer.*`, `src/can_socket.*` | Begrenzter Controllertransport und Lese-/Schreibzustandsautomaten |
| `src/program_controller.cpp` | Controller-Schreibhilfe der Qt-Anwendung |
| `tests/` | Offline-Tests, SocketCAN-Testprogramme und private Referenzdaten |
| `scripts/` | Build, Start, Paketierung, virtuelle CAN-Prüfungen und Fixture-/Katalogerzeugung |
| `translations/rnet_de_DE.ts` | Deutscher Qt-Linguist-Katalog; englische Quellsprache |

Interne `rnet_*`-Bibliotheks-/Hilfsprogrammnamen, der Qt-Übersetzungskontext `RNet`, die Endung `.R-net` und historische Nachweisdateinamen bleiben aus Kompatibilitätsgründen erhalten. Sie sind nicht der angezeigte Produktname.

## SQLite-Katalog

`supports_direct_edit` gibt jedes beschreibbare zugeordnete Ganzzahlfeld der Breite 1/2/4 mit passender Katalog-Speicherbreite frei, unabhängig vom ursprünglichen Oberflächeneditor. Benutzerdefinierte, Bitmasken- und Nullable-Felder verwenden den Rohwerteditor; zugeordnete Kind-3/4-Wertetabellen verwenden ihre ausdrücklichen Auswahllisten, auch bei skalierten Parametern. Unbrauchbare Wertetabellen werden nicht umgangen. Anzeigeumrechnungen werden auf Rohwerte nicht angewendet. Schreibgeschützte Zugriffscodes, unbekannte Dateiversionen und opake Texttypen bleiben eingeschränkt; Texteditor 17 behält die Windows-1252-Prüfung. `encode_parameter_value` prüft Rohwertgrenzen, Schritte, Vorzeichen und Speicherbereich; `edit_value` prüft die gewählte Berechtigung und aktualisiert Gruppenprüfsummen. Fixturefreie Qt-Tests prüfen jeden Wert des eingebetteten Standarddokuments, vergleichen die Oberflächenfreigabe bei Händler/Werk, ändern benutzerdefinierte Felder und Bitmasken mit exakter Rückkehr zu den Ausgangsbytes, lehnen ungültige Wertetabellen ab und reproduzieren betroffene Dateischreibpläne.

`resources/dfreernet.sqlite3` ist die geprüfte, versionierte Datenquelle. Sie enthält strukturierte Tabellen für Parameter, Parametertexte/-felder, Speicherzuordnungen/-gruppen/-abschnitte/-elemente, Editoren und Optionen, Dateinamen, Menüs und Ressourcentexte. Opake Vorlagen-/Referenzdaten bleiben als ausdrücklich benannte BLOBs erhalten. 64-Bit-Speicherschlüssel werden verlustfrei als Dezimaltext gespeichert.

Beim Build werden Prüfsumme und SQLite-Integrität geprüft und die Datenbank komprimiert eingebettet. Zur Laufzeit wird eine private temporäre Kopie ausschließlich lesend über QtSql/QSQLITE geöffnet. Der Katalog wird direkt aus den Tabellen geladen. Das lokale Programmverzeichnis enthält außerdem eine prüfbare Datenbankkopie unter `share/dfreernet/`. Änderungen an dieser Kopie ersetzen den eingebetteten Laufzeitkatalog nicht.

RND-Importe erzeugen neue Datenbankdateien in einer Transaktion mit Rückprüfung; vorhandene Dateien werden abgewiesen. Der importierte Katalog wird nicht automatisch für Controllerzugriffe aktiviert. Entwicklungswerkzeuge für Tabellenexport und Datenbankerzeugung liegen unter `scripts/export_catalog_tables.cpp` und `scripts/build_catalog_sqlite.py`; normale Builds importieren keine RND-Datei.

## Einstellungen und Übersetzung

Anwendungsidentität: `LocalRNet` / `dfreernet`, Version 2.0.0. Qt QSettings speichert Einstellungen am plattformüblichen Ort (unter Linux normalerweise `$XDG_CONFIG_HOME/LocalRNet/dfreernet.conf`). Beim ersten Start unter dem neuen Namen werden Schlüssel aus `LocalRNet` / `R-net Qt` nur übernommen, wenn der neue Speicher leer ist. Der alte Speicher bleibt erhalten. Andere gespeicherte Pfade bleiben bestehen; neue Standardpfade für Anwendungsdaten verwenden den neuen Namen.

US-Englisch ist die Quellsprache; Deutsch verwendet eine kompilierte Qt-`.qm`-Ressource. Übersetzungstexte im vorhandenen Kontext `RNet` ergänzen, Platzhalter erhalten, den `.ts`-Katalog aktualisieren und Übersetzungstests ausführen. Qt-Standardwidgets verwenden die installierten deutschen Qt-Übersetzungen.

Die Titelleiste zeigt `dfreernet <Version>` beziehungsweise `Dateiname — dfreernet <Version>`. Der Qt-Anzeigename bleibt kurz, damit die Plattform keinen zweiten ausgeschriebenen Produkttitel anhängt. Der Untertitel steht weiterhin in Dokumentation und Über-Dialog.

## Prüfung

GitHub Actions führt die referenzdatenfreie Suite `scripts/test.sh` für RELEASE und DEBUG in einem Fedora-44-Container aus. Qt läuft ohne Bildschirm; der Job greift nicht auf physische CAN-Hardware zu. Lokale Tests mit privaten Referenzdaten und virtuellem CAN bleiben getrennt.

```bash
scripts/test.sh
# Optionaler isolierter Heartbeat-Test; benötigt unshare/vcan-Unterstützung:
unshare --user --map-root-user --net python3 scripts/test_can_heartbeat.py
```

Integrationstests nicht auf eine echte CAN-Schnittstelle richten. Standardprüfungen arbeiten offline. Version 2.0.0 registriert 33 Offline-Testziele ohne zusätzliche referenzdatenabhängige Ziele. Weitere Fälle werden bei vorhandenen privaten Referenzdaten aktiviert. Sichtbare Änderungen durch Qt-Screenshots prüfen; die Tests speichern bereits Einstellungs- und Startansichten unter `analysis/`. Physischer Zugriff erfordert einen stillstehenden Rollstuhl und einen ausdrücklich autorisierten Vorgang. Aus einem Auftrag zur Quelltextänderung ergibt sich keine Schreibfreigabe.

## Lokale Artefakte und Wiederherstellung

`scripts/package.sh` erstellt `dist/dfreernet/bin` mit Anwendung und benötigten Controller-Hilfsprogrammen sowie zweisprachiger Dokumentation. Dieses Verzeichnis ist auf Linux-Rechner mit kompatiblem Qt 6 einschließlich QSQLITE-Treiber und zlib verschiebbar. Diese Systembibliotheken werden nicht mitgeliefert.

Buildverzeichnisse, Python-Caches, Mitschnitte und Sicherungsarchive sind generiert/privat und werden ignoriert. Quelltext, Referenzdaten und Dokumentation von Laufzeitmitschnitten trennen. Benutzerkonfigurationen beim Aufräumen nicht löschen.

Die rein lokalen Dateien `QUELLSTAND.sha256`, `LETZTE_SICHERUNG.txt` und `CHECKPOINT.json` dokumentieren Entwicklungsprüfsummen und wiederherstellbare Sicherungen. Sie bleiben zusammen mit Mitschnitten, persönlichen Konfigurationen und Build-Ausgaben außerhalb von Git. Frühere lokale Nachweise bleiben beim ursprünglichen Entwickler erhalten.

Eigenständig erstellter Code steht im Geltungsbereich von `SCOPE.de.md` unter GPL-3.0-only. Das lokale Programmverzeichnis enthält ausgenommene abgeleitete Katalog-, Text- und Vorlagendaten; Herkunft und Weitergabegrenzen stehen in `resources/PROVENANCE.de.md`. Die Codelizenz erlaubt keine Weitergabe der vollständig gebündelten Anwendung.

## Schlafsperre und Heartbeat-Wiederverbindung

`SleepInhibitor` verwendet asynchrone QtDBus-Aufrufe: einen logind-Dateideskriptor für `sleep:idle` (Fallback `sleep`) sowie ein Desktop-Inhibit-Cookie. Handles werden beim Deaktivieren/Beenden freigegeben; verspätete Antworten nach Abbruch oder Objektlöschung werden ebenfalls aufgeräumt. Die Sperre läuft nur im Hauptfenster, nicht in Controller-Hilfsprogrammen. Tests verwenden einen privaten D-Bus mit simulierten Diensten und prüfen Halten, Freigabe und verspätete Antworten. Standard-Oberflächentests deaktivieren echte Schlafsperren.

Der passive CAN-Indikator prüft zusätzlich Schnittstellenindex und IFF_UP. Nach USB-Neuanmeldung wird der Socket neu gebunden. Der virtuelle Regressionstest unterdrückt absichtlich die alte Fehlerbenachrichtigung und ersetzt die Schnittstelle; das Herz muss anschließend wieder auf echte Test-Heartbeat-Frames reagieren. Er prüft drei Testsendeframes vor und einen nach dem Schnittstellenwechsel, null vom Indikator.

Primärquellen: [systemd Inhibitor Locks](https://systemd.io/INHIBITOR_LOCKS/), [Idle Inhibition Service](https://specifications.freedesktop.org/idle-inhibit/0.1/index.html).

## Optionales Wine-Programmer-Unterprojekt

[`wine/README.de.md`](../wine/README.de.md) beschreibt die separate PE32-`ftd2xx.dll`,
die lokale Verarbeitung von USB-Kommandos und den nativen UDP-/SocketCAN-Proxy.
`wine/build.sh` baut das Unterprojekt; `python3 wine/tests/offline.py` prüft die
DLL unter Wine ohne CAN-Zugriff. `wine/run.sh --prepare-only` legt eine private
Kopie des installierten OEM-Programmers an. Der tatsächliche Start mit
`wine/run.sh` leitet CAN-Anforderungen des Programmers an `can0` weiter und
benötigt ausdrücklich freigegebene, stationäre Hardware. Die native Anwendung
ist nicht von dieser DLL abhängig.

## Linux-Begleitsteuerung

Beim Rücklesen nach dem Commit gilt weiterhin die 30-Sekunden-Bereitschaftsfrist. Ein anderer Client kann zwischen Statusantwort null und unserer anfänglichen Zugriffsanforderung das Repository übernehmen; der lokale Mitschnitt zeigt an dieser Stelle `CF80/0x26`. `RepositoryAcquireRejected` unterscheidet diese anfängliche Ablehnung von einem späteren ODI-80-Freigabefehler. Nur diese bekannte anfängliche Ablehnung erlaubt erneutes Warten auf Status und einen weiteren Leseversuch; Download, Metadaten und Commit werden nicht wiederholt. Eine ausdrücklich abgelehnte Anmeldung sendet keine aufräumende Freigabe. Unbekannte Ablehnungscodes, spätere Lesefehler und abweichende Daten bleiben unbestätigte Fehler. Simulierte Gegenstellen bilden verschachtelten Client-1-Verkehr, vorübergehenden fremden Zugriff und schließlich passendes Rücklesen auf beiden unterstützten Knoten nach; geprüft werden genau eine Speicheranforderung/ein Commit und keine Freigabe fremden Zugriffs.

Die Schreibzielauswahl verwendet `find_repository_target`: Status und vollständige betroffene Ausgangsdateien in den unterstützten Knoten 2 und 3 lesen und genau einen Treffer mit identischer Version und identischen Bytes verlangen. Anfängliches Schweigen oder die beobachtete ODI-80-Ablehnung `0x20` überspringt diesen Kandidaten; belegte Sitzung, unbekannte Ablehnung, Übertragungsfehler und mehrdeutige Treffer brechen ab. Während der Suche erfolgt kein Download. Der ermittelte Knoten steht in `target-node.txt` und `TARGET_VERIFIED`, wird an den dateibegrenzten Schreibtransport und Schreiber übergeben und durch den bisherigen Vergleich unter gehaltenem Zugriff erneut geprüft. Die Oberfläche verlangt zusammenpassende Ziel-/Freigabe-/Abschlussknoten und Dateianzahl. Flexible Adressen belegen keine Kompatibilität mit beliebigen Modulen oder Firmware; fehlgeschlagenes Schreiben wird nicht automatisch wiederholt. Der alte PID68-Einzelhelfer verwendet weiter Knoten 2.

`ConfigurationRead` startet den nativen Konfigurationsleser erst nach bestätigter BGM-Bereitschaft oder geprüfter Wiederaufnahme. `rnet_config_read --stdio AUSGABEVERZEICHNIS read` öffnet weder CAN-Socket noch Schnittstellen-Sperre: Das Kind sendet `TX ID#HEX` und empfängt `RX ID#HEX` über Pipes. Beide Transportwege verwenden `repository_read_policy.hpp`; der BGM-Elternprozess prüft jede Anfrage erneut und verwendet seinen vorhandenen Sender. Parameter-Downloads, Power- und Joystickbefehle passieren diese Prüfung nicht. Die Bedienung bleibt bis zum vollständigen Abschluss samt bestätigter Repository-Freigabe gesperrt. Normales Beenden erlaubt begrenztes Aufräumen ausschließlich mit Freigabeframes; Power-down, Verbindungsverlust und neuer Boot verwerfen ausstehende Anfragen sofort. Lesefehler führen nicht zu einer Wiederholung im selben Startzyklus.

`configuration_labels.cpp` liest die Katalogfelder `MODE_NAME` (Gruppe 0, nullbasiertes Element), `PROFILE_NAME` (Gruppe 1, nullbasiertes Profil) und `AXIS_NAME` (Gruppe 0, Element entspricht Auswahlcode `0x20 + Element`). Knoten 2 hat Vorrang; mehrdeutige andere Quellen führen zum Fehler. Konfigurierte Texte bleiben bis auf normalisierte Leerzeichen erhalten; fehlende Namen verwenden übersetzte Ersatztexte. `ConfiguredNames` validiert alle Tabellen zusammen. Profil-/Modusnamen werden bei Bedarf gekürzt; vollständig maskierte Tooltips zeigen den ganzen Text. Namen bestimmen keine Protokollnummern oder abgeleitete Sitzgeometrie. Private Sicherungen und Namenscache liegen unter Qt AppLocalDataLocation, zugeordnet über SHA256 des vollständigen Anmeldeprofils. Zwischengespeicherte Namen geben keine Steuerung frei; jeder Startzyklus verlangt erneutes Einlesen. Hauptbuild und Paket legen den Leser neben die BGM-Programmdatei; eigenständige Builds benötigen ihn zusätzlich. Rein lokale Extraktion ohne CAN: `rnet_config_read --labels EINGABE.R-net AUSGABE.json` (nur neue Ausgabedatei).

Das Linux-Bedienfeld im CJSM2-Stil behält das Designer-Layout und ergänzt `CjsmSoftkey` für getrennte Loslass-/Haltegesten. Der Helfer exportiert optionale `softkeys`-Metadaten: nullbasierte Modusschlüssel mit vier `{short,long}`-Paaren, `hold_ms`, vier boolesche `disabled`-Flags, `speed_step` und `function_names` aus dem Katalog. Quellen sind `SHORTCUT_KEY_[1-4]_(TIMED_)FUNCTION`, `SHORTCUT_KEY_TIMED_FUNCTION_TIME` (Rohwert ×100 ms), `DISABLE_SHORTCUT_[1-4]_KEY` und `SPEED_STEP_SIZE`. `ConfiguredNames` prüft die Erweiterung atomar; ältere Metadaten bleiben gültig. Fokusverlust, Ausblenden, Sperre, geänderte Belegung und Moduswechsel brechen Gesten ab, auch bei identischen Funktionscodes im neuen Modus. BGM-Modus-/Profil-/Übernahmeregeln bleiben bestehen. Unterstützte Lichtanforderungen laufen über `CanControl::accessory` bei bestätigter Profil-8-Übernahme: Licht `0C000404#`, links `0C000401#`, rechts `0C000402#`, Warnblinker `0C000403#`, entsprechend can2RNET `JoyLocal_V2.py`. Diese Umschaltungen sind Anforderungen, keine bestätigte Lichttelemetrie. Nicht unterstützte Funktionscodes erreichen keinen beliebigen CAN-Sender. Die getrennten MODE-/Speed-Tasten interpretieren die globale physische Tastentabelle nicht um. Die lokale Einstellungsfunktion zeigt Belegungen an und ändert keine CJSM2-Hardwareeinstellungen.

Das optionale Build-Ziel `ATTENDANT_SEATING_PDF` importiert vier geprüfte Referenzbilder von Seite 2 nach `attendant-seating-artwork`; die Quell-PDF wird nicht eingebettet. Das Linux-Fenster aktiviert `SeatView::loadReferenceArtwork`. Graue Teile liefern Alphamasken, markierte Vorlagenpixel die Hervorhebung; gedruckte Telemetrie und Beschriftungen liegen außerhalb der Darstellung. Die Referenzteile behalten dieselben normalisierten Maskenbits wie die Vektorgrafik. Die Darstellung ändert weder Funktionsfreigaben noch CAN-Nachrichten.

Die Offline-Ziele `configuration_display_names`, `configuration_stdio_transport` und `attendant_configuration_names` prüfen Indizes, fehlerhafte/widersprüchliche Namen, die Lese-Policy, Pipe-Antworten, Profilzuordnung des Cache, Startsperren und Abbruch. Oberflächentests verwenden synthetische Namen und erzeugen ein veröffentlichbares Bildschirmfoto. Vorhandene lokale Konfigurationssicherungen dürfen rein lesend untersucht werden; ihre Namen und Sicherungen gehören nicht in Git.

[`qt_attendant`](../qt_attendant/README.de.md) startet ohne Optionen mit geprüftem privatem Profil auf `can0`. `run.sh` richtet vor dem Live-Start `can0` und `can1` mit 125000 Bit/s ein (`RNET_BITRATE` ist optional). Bereits korrekt aktive Adapter bleiben unverändert; erforderliche Änderungen beachten die gemeinsame Schnittstellen-Sperre. Nur wegen fehlender Berechtigung gescheiterte `ip link set`-Befehle werden mit `sudo -n` wiederholt. Die Oberfläche läuft als normaler Benutzer. Einrichtungsfehler verhindern ihren Start; bereits ausgeführte Einrichtungsschritte werden nicht zurückgesetzt. Offline-/Empfangs-/Wiedergabe-/Hilfe- und Oberflächenprüfstarts überspringen diese Einrichtung. Direkte Binärstarts brauchen bereits eingerichtete Adapter.

Getrennte Protokollzustände prüfen Anmeldung, Gerätebestand, Konfiguration, Bereitschaft, Übernahme, Moduswechsel und Rückgabe. Joystick-Achsen reichen bis ±100; Speed wird separat geregelt. Oberflächeneingaben werden alle 50 ms aktualisiert und laufen nach 250 ms ab. Der 10-ms-CAN-Timer kann alte Eingaben nicht erneuern. Fokuswechsel erhalten Anmeldung, Übernahme, Modus und Speed, stellen aber sofort neutral. Die laufende Widgets-Oberfläche aktualisiert im Hintergrund ausschließlich Neutral; nach Rückkehr ist eine neue Betätigung nötig. Ohne frische Oberflächeneingaben greift weiterhin die Zeitüberwachung. Power-down sperrt die Ausgabe bis zum nächsten `00C`. Fensterschließen, SIGINT und SIGTERM fordern vor dem Ende die bestätigte Rückgabe an.

Die Tests verwenden simulierte Adapterbefehle, reine Zustandsautomaten, gespeicherte private Referenzen oder die Offline-Oberfläche. Fehlende private Mitschnitte führen zum Überspringen der betroffenen Fälle. Die jüngsten Start-/Beendigungs-/Fokusänderungen sind offline geprüft; ein neuer gemeinsamer Live-Test steht aus. Mit `-DDFREERNET_BUILD_ATTENDANT=OFF` entfallen BGM und dessen Widgets-Oberfläche.

Der Tray verwendet Qt Widgets (`QApplication`, `QSystemTrayIcon`, `QMenu`) mit dem Designer-basierten Widgets-Fenster. Einstellungen liegen unter `tray/startHidden` und `tray/minimize` in den App-QSettings. Diagnose ignoriert gespeicherte Tray-Einstellungen; `--no-tray` erlaubt sichtbaren Wiederzugriff. Ausblenden und Steuerungspause sind getrennt. Die ausdrückliche Pause erhält den Modultransport, gibt die Kontrolle zurück und sperrt Eingaben. Eine verspätete Übernahmebestätigung während der Pause wird sofort zurückgegeben; Fortsetzen wartet auf die Rückgabe und übernimmt nicht automatisch. Das zusätzliche Offline-Ziel `attendant_system_tray` simuliert die Tray-Verfügbarkeit. Widgets-Prüfungen bei ausgeblendetem Fenster prüfen neutrale Hintergrundeingaben; Menütests prüfen Einstellungen, Rückfallebene und Beenden.

`RegisteredResume` behandelt einen neuen App-Prozess am bereits laufenden Bus, wenn eine private `resume_reference` vorhanden ist. Wiederholter passender Fahrer-Heartbeat, C8/C9-Kennungen aller vier Gegenstellen in den erwarteten Slots, der bekannte siebenstufige Slot-0-POP-Lesedialog und der Vergleich beider variablen Werte samt ODI 0x40/0x50 sind Voraussetzung. Nur passende Antworten geben den bisherigen manuellen Übernahmeweg frei. Der Pfad sendet keine Geräteerkennung, Tabellenübertragung, Bereitschaftsresets, Profilwahl oder Joystickwerte. Der eigene Lesezugriff wird begrenzt aufgeräumt; ausdrückliche Ablehnungen fremder Sitzungen bleiben unangetastet. Das neue Offline-Ziel `attendant_registered_resume` prüft Annahme, falsche Kennungen/Clientadressen, veränderte Konfiguration, Konflikte, Fristen und Abbruch. `attendant_capture_decoder` prüft zusätzlich die Referenzextraktion. `tools/resume_reference.py` gewinnt die optionalen privaten Felder aus einem vollständigen Originalstart und erhält eine Sicherung. Der Benutzer hat Wiederaufnahme, Anmeldung/Deregistrierung und Steuerung am lokalen System bestätigt; breitere Hardware- und Fehlerfallprüfungen bleiben davon getrennt.

## Nativer IR-Editor

[`qt_iredit`](../qt_iredit/README.de.md) bearbeitet lokale RnIR3-Menüs und Pronto-Hex ohne Wine oder CAN. Der begrenzte native NRBF-Leser erhält Menüstruktur und beide Signalplätze; die physische Signalumrechnung bleibt experimentell. Der Hauptbuild enthält Offline-Prüfungen für Dateiformat und Qt-Widgets-Oberfläche.

Die BGM-Oberfläche verwendet jetzt Qt Widgets. `qt_attendant/attendant_window.ui` und `playback_window.ui` lassen sich mit Qt Designer bearbeiten; `JoystickView` ist eine hochgestufte QGraphicsView mit QGraphicsScene. Der 50-ms-Timer im GUI-Thread aktualisiert gehaltene Eingaben oder Neutral im Hintergrund; die Zeitüberwachung des Controllers bleibt unabhängig. Das Hauptfenster behandelt Fokus-/Ausblend-/Schließereignisse, der Tray fängt normales Schließen/Minimieren vor dem bestehenden Rückgabeablauf ab. Offline-Wiedergabe verwendet Widgets und erzeugt keinen CAN-Controller. `attendant_widgets_ui` ersetzt die QML-Prüfungen und prüft Maus-/Touch-Freigabe und Abbruch, volle/radial begrenzte Achsen, Fokus, Pause, ausgeblendete Übernahme, Tastatur, Übersetzung und Wiedergabe. Qt Quick, Quick Controls 2 und QuickTest sind keine Build-Abhängigkeiten mehr.

Auch das BGM-Einstellungsmenü ist ein Designer-Formular (`preferences_dialog.ui`). Lokale Anzeige-/Hotkey-Einstellungen liegen unter `bgm/ui`, die verzögert gespeicherte `saveGeometry`/`restoreGeometry`-Geometrie unter `bgm/windowGeometry` in denselben QSettings wie die Tray-Einstellungen. Der Ereignisfilter verarbeitet konfigurierbare einzelne Tastenkombinationen, ignoriert automatische Wiederholungen und fremde Fenster/Dialoge und nutzt den vorhandenen Kurz-/Halteablauf der Softkeys. Fokusverlust und Umbelegung brechen Gesten ab; Escape neutralisiert gehaltene Widgets und Controller-Achsen. Widget- und Tray-Tests verwenden getrennte temporäre Einstellungen.

Im bestätigten Sitzmodus 2 ersetzt `seat_panel.ui` mit dem hochgestuften `SeatPanel` und der eigenständig gezeichneten `SeatView`-QGraphicsScene den Joystick. Übernahme/Profil/Speed bleiben erhalten. Nur die Eingabequelle des aktiven Modus erreicht `setAxes`; inaktive Quellen können gehaltene Sitztasten nicht durch Neutral überschreiben. Zurück/Weiter senden begrenzte 250-ms-X-Impulse, Hoch/Runter aktualisieren gehaltene Y-Ausschläge ±100 und beenden sie bei Freigabe, Fokusverlust/Ausblenden, Sperre, Pause und Moduswechsel. `SeatingSelection` erkennt passiv vollständige Anzeigetransaktionen aus `0C180400#0202`, `0C180401` und `0201` mit maximal einer Sekunde Dauer. Lokale Auswahlcodes 20/21/22/23/2D/2E/2F stehen für Lift/Rücken/Kanteln/Beinstütze/Beinlänge/linke/rechte Fußablage. Sie sind keine Positionsmessungen. Unbekannte, unvollständige oder widersprüchliche Auswahl bleibt grau; Bewegungstasten verlangen eine bekannte Achse. Die Oberfläche schaltet die Live-Markierung nicht aufgrund des eigenen Befehls weiter. Die Offline-Simulation schaltet alle 16 Funktionscodes lokal durch. Der empfangende Decoder meldet keine Geräte an und führt keine Controller-Abfragen oder -Schreibvorgänge aus.

`SeatingNavigation` ergänzt den Umlauf für die vom Rollstuhl bestätigte Funktionsfolge: normale Bestätigung eines anderen Codes beendet den Schritt, dieselbe bestätigte Auswahl gilt als begrenzter Endpunkt und startet Gegenschritte bis zum bestätigten anderen Endpunkt. Jeder Schritt verwendet 250 ms X-Auslenkung und mindestens 100 ms Neutralpause; Y bleibt immer null. Pro Schritt gilt eine Sekunde Frist, für den ganzen Vorgang maximal 20 Sekunden und höchstens 16 unterschiedliche Funktionen. Timeout, Konflikt, erkannter Kreis, Fokusverlust oder Abbruch stoppen neutral. Ein Timeout beweist keinen Endpunkt. Bestätigungszähler unterscheiden neue vollständige Anzeigeblöcke von wiederholter UI-Aktualisierung. Alle Codes 20–2F werden angenommen; für die neun noch nicht benannten Codes bleiben die Stuhlteile grau und eine gelbe Nummer kennzeichnet die Auswahl. Keine deaktivierten Controllerfunktionen werden freigeschaltet.

## BGM-BLE und eigenständiges Android

`qt_bgm_remote/` enthält den gemeinsamen Qt-BLE-Client und die gemeinsame
BGM-Oberfläche für Linux und Android. `qt_attendant` startet diesen Client;
`android_bgm_remote/build-qt.sh` baut dieselbe Quelle für Android. Die rnetbridge
ist die einzige BLE-Gegenstelle und führt Registrierung, CAN-Handshakes,
Eingabe-Watchdog und CAN-Auswertung aus. Der WLAN/can0-Gateway wird später
vollständig durch direkten CAN ersetzt. Siehe [Architektur](BGM-ARCHITECTURE.de.md)
und [Protokoll](BGM-BLE-PROTOCOL.md). Die frühere Qt-CAN-Anwendung bleibt als
nicht installiertes `qt_attendant_can_legacy` für Diagnose und Regressionstests.

## CJSM2-EEPROM-Analyse

[EEPROM lesen und dekodieren](EEPROM.de.md) beschreibt das gesondert geprüfte Rohspeicherprotokoll, die 4-KiB-Feldzuordnung, Bezüge zur BGM-Anmeldung und die abgelehnte ROM-Anfrage. Diese Befunde ergänzen keine allgemeine Speicher-Dump-Funktion in der Oberfläche. Gerätespezifische Dumps, CAN-Protokolle, Decoder-Artefakte und die vollständige zweisprachige Falldokumentation bleiben unter ignoriertem `analysis/cjsm2/`; ihre Dekodierung erfolgt offline. Physisches Lesen ist eine gesondert freigegebene Operation, kein Integrationstest.
