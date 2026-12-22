# R-Net Steuerung für Linux

Die aktive Linux-BGM ist jetzt ein reiner BLE-Client der rnetbridge und verwendet dieselbe Quelle wie Android. [Aktuelle Architektur und Bedienung](../docs/BGM-ARCHITECTURE.de.md).

## Frühere CAN-Implementierung: nur Diagnose und Regressionstests

Die folgenden technischen Hinweise beziehen sich auf `qt_attendant_can_legacy`, nicht auf die aktive BGM.


[English](README.md) | [Deutsch](README.de.md)

Teil von dfreernet 2.0.2. Fenster, Tray und Starter verwenden den Namen **R-Net Steuerung** und ein gemeinsames blaues Joystick-Symbol.

Qt-6-/C++17-Anwendung für die hier aufgezeichnete und getestete R-net-Konfiguration: Begleitgerät in Slot 0, Fahrergerät in Slot 1, PM in Slot 3 und Begleitprofil 8. Modus 1 ist Fahren, Modus 2 Sitzverstellung. Gerätebestand, Identitäten und Starttabellen kommen aus einem privaten Profil.


Die Oberfläche verwendet **Qt Widgets und Qt Designer**. Das Fensterlayout lässt sich in [attendant_window.ui](attendant_window.ui), die Offline-Wiedergabe in [playback_window.ui](playback_window.ui) mit Designer bearbeiten. Das hochgestufte Widget `attendant::JoystickView` verwendet `QGraphicsView`/`QGraphicsScene` aus `joystick_view.cpp`. Maus-/Touch-Eingabe, Oberflächen-Heartbeat, Neutralstellung bei Fokusverlust und Tray-Abläufe arbeiten weiter mit dem vorhandenen Controller. Qt Quick/QML wird nicht mehr benötigt.

## Bedienung im CJSM2-Stil

Das Linux-BGM verwendet ein dunkles Display mit vier blauen seitlichen Softkeys: **1/2 links**, **3/4 rechts**. Das obere Symbol bezeichnet die Kurzfunktion, das kleinere untere die Haltefunktion. Loslassen vor der konfigurierten Haltezeit fordert die Kurzfunktion an; Halten fordert einmalig die Zweitfunktion an und unterdrückt die Kurzfunktion. Laufende Statusaktualisierungen starten die Haltezeit nicht neu. Fokusverlust, Ausblenden, gesperrte Bedienung, Moduswechsel und geänderte Belegungen brechen den Tastendruck ab.

Das frische Einlesen beim Start liefert die vier Kurz-/Haltebelegungen des aktuellen Modus, Haltezeit, Tastensperren und Speed-Schrittweite. In der lokalen Konfiguration stehen 1,5 Sekunden; die Oberfläche liest diesen Wert aus der Datei. Fehlende Belegungen bleiben frei. Demobelegungen gelten ausschließlich für die Offline-Simulation. **MODE** verwendet weiterhin den bestätigten Wechsel Fahren/Sitzverstellung bei festem Profil 8. Die **orangerote Schildkröte** senkt den Speed-Grenzwert, der **grüne Hase** erhöht ihn, jeweils im Bereich von 0 bis 100 %; die mittlere Speed-Taste behält ihren bisherigen Umlauf. Der Joystick erreicht weiterhin ±100 unabhängig vom Speed-Grenzwert. Im Sitzmodus bleiben die tatsächliche konfigurierte Auswahl, gelbe Zeichenbefehle, Pfeiltasten und Cursortasten erhalten.

Unterstützte Softkey-Funktionen sind Licht/Blinker links/Blinker rechts/Warnblinker, Modus auf/ab beziehungsweise direkt Modus 1/2 sowie Speed auf/ab. Lichttasten senden nur bei bestätigter BGM-Übernahme Umschaltanforderungen; die Anzeige behauptet keinen bestätigten Lampenzustand. Einstellungen öffnet das lokale Menü mit Reitern; der Reiter Softkeys zeigt die Controller-Belegungen schreibgeschützt. Andere konfigurierte Funktionen, darunter weitere Modi, direkte/gehaltene Aktuatorbefehle, Hupe, IR und Bluetooth, behalten ihre Namen/Symbole, stehen aber nicht zur Ausführung bereit; eine nicht unterstützte Haltefunktion löst niemals ersatzweise die Kurzfunktion aus. Es gibt keinen neuen allgemeinen Sender für beliebige Funktionscodes ; die automatische Übernahme beim normalen App-Start ist unten beschrieben. Die globalen Belegungen physischer CJSM2-Tasten werden durch die gesonderten BGM-Tasten MODE/Speed nicht emuliert.

Das Layout bleibt in Designer bearbeitbar. Die Standardgrafik ist eigenständig gezeichnet; die optionale lokale Handbuchgrafik ist unten beschrieben. Vorlage: [Permobil – Assignable buttons and softkeys](https://cdn2.hubspot.net/hubfs/7368006/Academy/Content/PDF/Assignable%20buttons%20Quick%20start.pdf).

[Fahren](../docs/screens/attendant-gui3d-drive-de.png) · [Sitzverstellung](../docs/screens/attendant-gui3d-seat-de.png) — Offline-Beispiele mit allgemeinen Namen, keine Hardwareprüfung.

### Kompaktes Layout, Menü und Hotkeys

Das Fenster startet ohne gespeicherte Geometrie mit **480 × 510 Pixeln**. Fahr- und Sitzansicht teilen eine gemeinsame Anzeigefläche; Fenstergröße und Mindestgröße bleiben beim Moduswechsel gleich. Die Fenstergröße bleibt frei veränderbar und gespeichert. Je zwei Softkeys pro Seite füllen gemeinsam die gesamte Höhe der Grafikfläche mit gleich großen Tasten. Kleinere Symbol-Softkeys lassen mehr Platz für Joystick und Sitzgrafik; Funktionsnamen stehen im Tooltip. **Menü** oder **,** öffnet den Designer-Dialog mit vier Reitern:

- **Anzeige:** kompaktes Layout, seitliche Softkeys und Diagnosezähler ein-/ausblenden.
- **Hotkeys:** Tasten einzeln ändern, löschen oder auf Standard zurücksetzen. Doppelte Belegungen und reservierte Navigationstasten werden abgewiesen.
- **Softkeys:** Kurz-/Haltefunktionen des aktuellen Modus aus der Controller-Konfiguration ansehen.
- **Sitzbeschriftungen:** Anzeigenamen für Optionen 1–4 frei vergeben. Leere Felder verwenden wieder Controller-Namen oder Option X. Die lokalen Namen werden gespeichert und ändern keine CAN-Auswahl oder Bewegungsfreigabe. Beispielsweise lassen sich Option 2 als Beinlänge, Option 3 als Fuß links und Option 4 als Fuß rechts beschriften.

Standard: **F1–F4** für die vier Softkeys (kurz/halten), **M** nächster Modus, **F8** Übernehmen/Zurückgeben, **+ / −** Speed, **S** Speed durchschalten, **F9** Steuerung pausieren/fortsetzen, **Esc** lokale Eingabe neutralisieren. Fortsetzen übernimmt die Kontrolle nicht automatisch. Die Sitzbelegungen sind jetzt ebenfalls konfigurierbar: standardmäßig ←/→ Auswahl, ↑/↓ während des Haltens verstellen. Alle 16 BGM-Aktionen erscheinen im Hotkey-Reiter. Sämtliche sichtbaren Hotkey-Hinweise sind hellblau und fett; nur passende Zeichen in Wörtern werden unterstrichen. Kommt die Taste im Label vor, wird nur die erste passende Stelle unterstrichen (z. B. M in MODE, S in Speed). Sonst wird das Kürzel rechts in derselben Zeile ergänzt; bei Symbol-Softkeys unten mittig unter den senkrechten Symbolen. Es entstehen keine zusätzlichen Alt-Kürzel. Frühere Standardbelegungen Strg+M, Strg+S und Strg+, werden kollisionsfrei auf M, S und Komma umgestellt; eigene Belegungen bleiben erhalten. Standardnavigation (Tab/Umschalt+Tab, Leertaste/Enter, Alt+F4, Esc im Dialog) ist im Menü aufgeführt und bleibt fest. Alte elfteilige Belegungen werden um die Sitzfunktionen und Speed ergänzt; das alte Modus-Standardkürzel F6 wird dabei auf M umgestellt. Hotkeys wirken nur im sichtbaren, aktiven BGM-Hauptfenster; in Dialogen und im Tray sind sie inaktiv. Fokusverlust verwirft angefangene Tastendrücke und neutralisiert die Eingabe, ohne die Kontrollzuordnung aufzuheben.

**Position und Größe des Fensters bleiben gespeichert**, auch über Tray-Ausblenden und App-Neustart hinweg. Qt stellt die Geometrie auf verfügbaren Bildschirmen wieder her. Layout und Hotkeys liegen unter `bgm/ui`, die Fenstergeometrie unter `bgm/windowGeometry` in den lokalen Qt-Einstellungen (normalerweise `~/.config/LocalRNet/qt_attendant.conf`). Diese Einstellungen ändern keine Controller-Konfiguration.

[Anzeige-Einstellungen](../docs/screens/attendant-settings-display-de.png) · [Hotkeys](../docs/screens/attendant-settings-hotkeys-de.png) · [Sitz-Hotkeys](../docs/screens/attendant-settings-hotkeys-seating-de.png) · [Sitzbeschriftungen](../docs/screens/attendant-settings-seat-labels-de.png)

Maus- und Touchsteuerung starten nur innerhalb des sichtbaren Joystick-Kreises. Ein Druck außerhalb bleibt neutral, auch wenn der gedrückte Zeiger anschließend in den Kreis gezogen wird. Erst Loslassen und ein neuer Druck im Kreis starten eine neue Betätigung. Eine im Kreis gestartete Betätigung bleibt beim Ziehen radial auf 100 % begrenzt.

Der Tacho hat eine logarithmische Skala von 0 bis 13 km/h mit mehr Platz für niedrige Geschwindigkeiten. Trip und Gesamtstrecke stammen aus aktuellen CAN-Meldungen (`0x1C300204` oder `0x1C300304`) und werden in Kilometern angezeigt. Halbkreis und km/h-Feld verwenden den CAN-Frame `0x140C0301`, wenn in der lokalen BGM-Einstellung `bgm/canSpeedKmhPerCount` der bestätigte Faktor in km/h pro Rohwertschritt steht. Das vorzeichenbehaftete 16-Bit-Feld wird in Little-Endian gelesen und als Betrag angezeigt. Ohne Kalibrierung oder nach einer Sekunde ohne gültige Meldung erscheint ein Strich. Auch fehlende oder alte Streckenwerte erscheinen als Strich.

Eine orange Schildkröte in der BGM-Kopfzeile zeigt die vermutete Geschwindigkeitsbegrenzung aus den Beinstützen-Mitschnitten an. Die Anzeige benötigt das aufgezeichnete Paar `0C140400#82` und `14300301#29`. Sie erlischt bei einem Statuswechsel, bei `14300301#64` oder nach drei Sekunden ohne passenden periodischen Status.

### Fahren mit den Cursortasten

Im Fahrmodus steuern ↑/↓ vorwärts/rückwärts und ←/→ links/rechts. Jede Richtung beginnt mit 10 % Joystick-Auslenkung und steigt beim Halten über fünf Sekunden gleichmäßig auf 100 %. Vorwärts/rückwärts und Lenken lassen sich kombinieren; die Auslenkung bleibt kreisförmig auf 100 % begrenzt. Die eingestellte Fahrgeschwindigkeit bleibt unverändert. Loslassen beendet die jeweilige Richtung sofort; ein neuer Tastendruck beginnt wieder langsam. Gegensätzliche Tasten neutralisieren die Eingabe, bis alle Richtungstasten losgelassen wurden. Esc, Fokusverlust, Ausblenden und Moduswechsel neutralisieren ebenfalls. Die im Menü konfigurierten Sitz-Richtungstasten gelten im Fahrmodus für die entsprechenden Fahrtrichtungen; deaktivierte Hotkeys, Dialoge und Eingabefelder bleiben ausgenommen.

## Gesamte Bedienoberfläche mit Qt 3D

Alle Bewegungspfeile sind rot und haben die Lift-Stärke. Lift und Beinlänge stehen mittig. Kanteln und Fußablagen verwenden 90°-Bögen um die Hinterkante. Der Rückenbogen liegt links aus Sitzperspektive, mit Radius halbe Rückenlänge und 0° hinten / 90° oben im Bereich 0–110°. Engere Streben erhalten einen gemeinsamen mittigen Pfeil im Uhrzeigersinn von −90° nach 180° (bei dieser Winkeldefinition −90° Drehweg). [Alle aktuellen Sitzansichten](../docs/SEATING-3D.de.md).

Der Sitz verwendet jetzt die 15 tatsächlichen Volumenkörper aus dem [bearbeitbaren FreeCAD-Modell](../cad/bgm-seat/README.de.md). Der geprüfte Export `assets/bgm-seat.json` enthält geglättete Flächennetze, lokale Positionen und Gelenkgruppen aus der FCStd-Datei. Er wird als Qt-Ressource eingebettet; FreeCAD ist nur zum erneuten Export erforderlich, nicht beim Start des BGM. Auswahlmasken, graue/gelbe Hervorhebungen, Bewegungspfeile und Eingabesperren bleiben erhalten.

[Fahransicht](../docs/screens/attendant-gui3d-drive-de.png) · [Sitzansicht](../docs/screens/attendant-gui3d-seat-de.png)

Oben zwischen den seitlichen Tasten zeigt ein schmaler zehnteiliger Batteriebalken den Ladezustand im Fahr- und Sitzmodus. Drei rote, vier gelbe und drei grüne Segmente bilden die Skala; Segmente oberhalb des Füllstands sind grau. Der Prozentwert bleibt im Tooltip und für Screenreader verfügbar. Die Anzeige liest ausschließlich den periodischen PM-Frame `1C0C0300` (ein Byte, 0–100 %) des lokal geprüften Powermoduls in Slot 3. Sie sendet keine Batterieabfragen und schätzt keinen Ladezustand aus anderen Messwerten. Nach fünf Sekunden ohne gültigen Wert sowie bei System-Aus oder Verbindungsverlust werden alle Segmente grau statt einen alten Ladezustand anzuzeigen. Im Offlinebetrieb bleibt der Wert ohne eingespeiste Testdaten unbekannt.

BGM übernimmt **Low Battery Flash Level** (Parameter 73, Anzahl leuchtender Balken) aus der Controller-Konfiguration. Bei aktivem **Low Battery Alarm** (1055) gibt BGM zu Beginn der Warnung einmal den Systemton aus. Rahmen und leuchtende Segmente blinken langsam, bis der Ladezustand über die Schwelle steigt oder der Messwert verfällt.

Im Desktopbetrieb rendert eine gemeinsame Qt-3D-Szene die gesamte Hauptoberfläche: Statusanzeigen, Softkeys, Joystick, Sitzsteuerung und Tasten. Die vorhandenen Widgets liefern eine transparente GUI-Textur; der Sitz wird im ausgesparten Anzeigebereich als räumliches Modell gerendert. Maus, Tastatur, Fokus und Haltegesten laufen weiterhin über die ursprünglichen Bedienelemente. Änderungen und Fenstergrößen werden automatisch übernommen; `--screenshot` erfasst beide Renderdurchgänge.

`RNET_GUI3D=0` aktiviert die bisherige Widget-Oberfläche mit eingebettetem 3D-Sitz. `RNET_SEAT3D=0` deaktiviert standardmäßig beide 3D-Ansichten. `RNET_GUI3D=1` erzwingt die gemeinsame Szene auch für gezielte Renderprüfungen. Dialoge bleiben eigene Fenster.

Im Desktopbetrieb wird eine echte Qt-3D-Szene in die Sitzsteuerung eingebettet. Rücken, Sitz, Beinstützen und Fußplatten sind abgerundete räumliche Körper mit gemeinsamer Kamera, Beleuchtung und Tiefentest. Die beiden Fußplatten verwenden dieselbe Geometrie, stehen nebeneinander und bleiben parallel nach vorn ausgerichtet. Ihr Gelenk liegt an der hinteren Kante; Auf-/Abklappen gehört zur X-Achse, nicht zu einem seitlichen Schwenken.

Die bestätigte Zeichenmaske und Sitzfunktion bestimmen die Hervorhebung: Beinstützen markieren die Stützen, Beinlänge die teleskopischen unteren Abschnitte; einzelne Fußplatten werden separat gelb. Bewegungssymbole werden in derselben 3D-Szene dargestellt. Die Form zeigt die ausgewählte Funktion, keine gemessenen Positionen. Bedienung und CAN-Freigaben bleiben beim bestehenden Controller.

Benötigt werden zusätzlich die Qt-Module **3DCore, 3DRender und 3DExtras**. `RNET_SEAT3D=0` aktiviert die Vektoransicht; die Plattformen `offscreen` und `minimal` verwenden sie automatisch für kopflose UI-Tests. Der separate Prüflauf `attendant_seat3d_preview` rendert echte 3D-Vorschaubilder ohne Controller oder CAN-Zugriff.

## Vektorvorlage aus der lokalen Anleitung

Mit `ATTENDANT_SEATING_PDF` wird die lokale **Assignable buttons Quick start.pdf** eingebunden. Verwendet werden die Sitzgrafiken aus Tabelle A auf Seite 2:

```sh
cmake -S . -B build/RELEASE -DATTENDANT_SEATING_PDF="/pfad/zu/Assignable buttons Quick start.pdf"
scripts/build.sh
```

Der Import prüft den PDF-Hash und extrahiert vier Originalbilder mit Poppler `pdfimages`. Die Sitzelemente werden mit geglätteten Bézier-Konturen und getrennten Schattierungen vektorisiert. Rücken, Sitz, linke/rechte Fußablage und Richtungspfeile liegen als einzelne SVGs sowie als zusammengesetzte SVG-Ansichten vor; die App zeichnet dieselben Pfade direkt mit Qt und verwendet dafür keine Pixelbilder. Der Import benötigt zusätzlich `potrace` sowie Pillow, NumPy, SciPy und fontTools. Mit `ATTENDANT_ARTWORK_PYTHON` lässt sich der dafür verwendete Python-Interpreter wählen. Grafiken und Herkunftsmanifest liegen unter `build/RELEASE/attendant-seating-artwork/` außerhalb von Git; eine lokale Installation übernimmt dieses optionale Verzeichnis. Diese Referenzbilder bleiben Fremdmaterial außerhalb der Lizenz für den eigenen Code. Ohne die optionalen Bilder steht die eigenständige Vektorgrafik zur Verfügung. `RNET_SEATING_ARTWORK` kann zur Laufzeit auf ein importiertes Verzeichnis zeigen.

Das Linux-BGM setzt graue und gelbe Teile der Vorlage anhand der bestätigten Zeichenmaske zusammen, einschließlich der einzelnen Fußablagen. Die Fußablagen werden als vollständiges, gleich geformtes Paar, parallel nach vorn ausgerichtet aufgebaut; Senkrechte Pfeile für das Auf-/Abklappen erscheinen unter der jeweils hervorgehobenen Ablage. Links/rechts bezieht sich auf die sitzende Person. Beinstützen verwenden die Bewegungssymbole aus Axis 4, Beinlänge zusätzlich den senkrechten Längenpfeil aus Axis 14. Diese Symbole richten sich nach der bestätigten Sitzfunktion; die empfangene Zeichenmaske bestimmt weiterhin die gelb hervorgehobenen Körperteile und die Bewegungsfreigabe. Gedruckte Batteriebalken, englische Beispielnamen und Speicherbeschriftungen werden ausgeblendet. Unter dem Bild steht der tatsächliche konfigurierte Achsenname. ICS-Optionen ohne gespeicherten Namen erscheinen neutral als **Option 1–4**, nicht mit den mechanischen Beispielnamen aus der PDF. Verfügbarkeit und Bewegungsfreigabe bleiben unverändert. Lokal ist die angegebene PDF bereits eingerichtet; die daraus erzeugte Vorschau liegt im privaten Analyseverzeichnis. Die Bilder dieses optionalen 2D-Abschnitts zeigen frühere Rückfallansichten; die aktuellen 3D-Bilder sind oben verlinkt.

## Start ohne Optionen

Beim normalen **App-Start übernimmt das BGM einmalig automatisch**, sobald Anmeldung/Wiederaufnahme bestätigt und die aktuelle Konfiguration vollständig gelesen und freigegeben ist. Dies gilt auch beim Start im Tray. Die Übernahmeanfrage wählt direkt den zuletzt bestätigten BGM-Modus vor; PM-Bestätigung bleibt erforderlich. Modus 1 (Fahren) oder 2 (Sitz) wird unter `control/lastMode` in den lokalen Qt-Einstellungen gespeichert. Ohne gespeicherten Modus gilt Fahren. Joystick-Eingaben bleiben neutral. Nach Rückgabe, Pause oder fehlgeschlagener Übernahme gibt es keine automatische Wiederholung. `--registration-only`, Offline, Beobachtung und Wiedergabe fordern keine automatische Übernahme an.

**Das originale BGM (Begleitsteuerungsmodul) muss vor dem Start des Emulators vom R-net-Bus abgeklemmt sein und während des gesamten Emulationsbetriebs abgeklemmt bleiben.** Emulator und Original verwenden dieselbe aufgezeichnete Modulkennung und denselben Slot; sie dürfen nicht gleichzeitig am Bus aktiv sein.

```sh
qt_attendant/run.sh
```

Oder nach dem Bauen:

```sh
build/RELEASE/qt_attendant_can_legacy
```

Die Anwendung **vor dem Einschalten des Rollstuhls** öffnen. Standard ist Steuerungsbetrieb auf `can0`. `run.sh` richtet vor dem App-Start **can0 und can1 mit 125.000 Bit/s** ein und schaltet beide auf UP. Bereits mit dieser Bitrate aktive Adapter bleiben unverändert. Beim direkten Start der Binärdatei müssen die Schnittstellen bereits eingerichtet sein. Anschluss und galvanische Trennung beschreibt die [Verbindungsanleitung](../README.de.md).

Für die Einrichtung werden `ip` (iproute2) und Python 3 benötigt. Fehlen Netzwerkrechte, versucht das Skript ausschließlich die nötigen `ip link set`-Befehle über `sudo -n`; die App selbst läuft als normaler Benutzer. Falls sudo ein Passwort verlangt, zuerst `sudo -v` im selben Terminal ausführen und danach `qt_attendant/run.sh` erneut starten. Beide Adapter müssen vorhanden sein. Fehlende Adapter, eine belegte Schnittstellen-Sperre oder ein Einrichtungsfehler verhindern den App-Start. Bereits erfolgte Einrichtungsschritte bleiben bei einem späteren Fehler bestehen. Für eine andere bekannte Bus-Bitrate kann `RNET_BITRATE` gesetzt werden; Standard ist `125000`. Die App verwendet weiterhin standardmäßig nur `can0`; `can1` wird eingerichtet, aber nicht von ihr verwendet.

Das BGM nimmt beim Einschalten am gemeinsamen Gerätedialog teil. Ein unbekanntes vorhandenes BGM wird auf Systemanforderung registriert; ein fehlendes zuvor registriertes BGM wird nach der Benutzerbeobachtung vom System ausgetragen. Der Emulator bleibt deshalb über Aus-/Einschaltzyklen geöffnet. **Ist das BGM bereits registriert und der Bus läuft, kann ein neu gestarteter App-Prozess die bestehende Zuordnung prüfen und wieder aktiv werden.** Dafür ist die unten beschriebene private Wiederanbindungsreferenz erforderlich. Ohne diese Referenz wartet die App weiter auf den gemeinsamen Einschaltvorgang. Ausblenden und Steuerungspause erhalten die Modulverbindung. Nach erkanntem Ausschalten bleibt die Ausgabe bis zum nächsten `00C` gesperrt. Nach einem CAN-Abbruch oder einem Ausfall der Kontrollmeldungen startet BGM bei neuen Meldungen die Prüfung der bestehenden Anmeldung mit derselben Wiederanbindungsreferenz. Sobald die Prüfung und das erneute Konfigurationslesen abgeschlossen sind, lässt sich die Steuerung über **Übernehmen** wieder freigeben.

Hinweis bei Profilen ohne Wiederanbindungsreferenz (offline, synthetische Schnittstelle):

![Power-on](../docs/screens/attendant-power-on-wait-de.png)

Die App sendet zunächst ihren normalen Identitätsblock. Erkennt das System das registrierte BGM, folgt der normale Start. Fordert das System ausdrücklich eine Erst-Anmeldung an, beantwortet die App diese nach Prüfung des bekannten Gerätebestands. Sie überträgt ausschließlich die eigenen Slot-0-Tabellen und wartet abschnittsweise auf passende Antworten der anderen Geräte. Nach einer Erst-Anmeldung zeigt sie den erforderlichen Neustart an. Beim nächsten Einschalten bleibt die App geöffnet und versucht wieder den normalen Start. Es gibt keine Wiederholschleife nach einer Ablehnung oder Zeitüberschreitung.

Die Übernahme ist erst nach vollständig bestätigtem Identitäts-, Konfigurations- und Bereitschaftsdialog möglich. Sie erfolgt durch die Taste **Übernehmen** bei zentriertem Joystick. Profil-/Moduswechsel und Rückgabe warten zuerst auf die bestätigte Suspendierung. Bei der Rückgabe wählt das reale Fahrergerät seinen Modus; die App bestätigt erst dessen vollständige Antwortfolge.

## Konfiguration und konfigurierte Namen

Nach bestätigtem BGM-Start oder geprüfter Wiederaufnahme liest die App automatisch eine aktuelle Controllerkonfiguration, bevor sie die Bedienung freigibt. Sie zeigt die konfigurierten Profil-, Modus- und Sitzachsennamen an, auch für zusätzliche Sitzfunktionen. Namen erscheinen wie konfiguriert, unabhängig von der Oberflächensprache. Fehlende Namen verwenden die bisherigen übersetzten Bezeichnungen. Der Tooltip der Profiltaste enthält die vollständigen Namen und Nummern.

Das Einlesen verwendet `rnet_config_read` neben der BGM-Programmdatei und läuft über den bestehenden BGM-Sender samt Schnittstellen-Sperre. Hauptbuild und Paket liefern das Hilfsprogramm mit; bei einem eigenständigen BGM-Build muss es ebenfalls danebenliegen. Bis zum vollständigen Lesen und Freigeben des Repository-Zugriffs bleibt die Bedienung gesperrt. Ein Lesefehler wird angezeigt und nicht automatisch wiederholt. Beim nächsten Einschalten des Rollstuhls folgt nach Modulbereitschaft ein neuer Lesevorgang. Es werden keine Parameter geändert. Beim normalen App-Start folgt danach die einmalige Übernahme im gespeicherten Modus.

Sicherungen und zwischengespeicherte Namen bleiben privat, normalerweise unter `~/.local/share/LocalRNet/qt_attendant/configuration/<Profil-Hash>/`. Zwischengespeicherte Namen gelten nur für das passende Anmeldeprofil und ersetzen das erneute Einlesen nicht. Die `read-*`-Verzeichnisse enthalten lokale Sicherungen und Protokolle; sie gehören nicht in Git. Offline-, reiner Empfangs- und Wiedergabebetrieb führen diese Abfrage nicht aus. Andere Anzeigenamen erweitern die unterstützten Modi nicht: Profil 8 und Modi 1/2 gelten weiterhin.

![Konfigurierte Namen, synthetisches Offline-Beispiel](../docs/screens/attendant-configured-names-demo.png)

## Bedienung

Neben dem Joystick gibt es drei Tasten:

- **Übernehmen / Zurückgeben:** Übernahme bei zentriertem Joystick; Rückgabe auch bei ausgelenktem Joystick mit sofortiger Neutralstellung.
- **Profil:** wechselt die beiden Modi innerhalb des festen Begleitprofils 8. Der neue Modus erscheint erst nach seiner Bestätigung.
- **Speed:** durchläuft 0, 20, 40, 60, 80 und 100 %. Der Startwert ist 20 %.

Joystick-Auslenkung und Speed sind getrennt: Der Joystick reicht in allen Modi bis ±100; Speed wird separat über `0A040000` gesendet. Die radiale Begrenzung, Neutralzone und Freigabeprüfung gelten weiter.

![Offline-Oberfläche](../docs/screens/attendant-widgets-de.png)

Die App bleibt beim Ausschalten des Rollstuhls geöffnet. Ein neues `00C` startet den nächsten Gerätedialog. X, Alt+F4 und normales Fensterschließen blenden die Anwendung im Tray aus. Vollständiges Beenden erfolgt über **Beenden** im Tray-Kontextmenü; dabei sowie bei Strg+C oder SIGTERM versucht sie zuerst die bestätigte Rückgabe. Dieser Ablauf ist begrenzt; fehlt eine Bestätigung, endet die eigene Ausgabe und der Fehler wird protokolliert. Ein nicht abfangbarer Prozessabbruch kann keinen CAN-Dialog mehr ausführen.

## Sitzmodus

Im **Modus 2** ersetzt eine Sitzgrafik den Joystick. Der Name zeigt die vom Sitzmodul gemeldete Auswahl. Die gelben Teile folgen den vollständigen Sitzanzeige-Zeichenbefehlen; die ICS-Freigabe stammt aus der frisch gelesenen Symbol-Reihenfolge. Die Grafik zeigt keine gemessenen Positionen oder Winkel. Im Fahrmodus bleibt der Joystick erhalten.

- **Zurück / Weiter:** durchlaufen die vom Rollstuhl freigeschalteten Funktionen mit Umlauf in beiden Richtungen. Ein normaler Schritt ist ein begrenzter Links-/Rechtsimpuls. Begrenzt das System die Auswahl am Listenende und bestätigt dieselbe Funktion erneut, läuft die App mit bestätigten Gegenschritten zum anderen Ende. Währenddessen sind weitere Auswahl- und Bewegungstasten gesperrt. Ohne Antwort wird neutral abgebrochen; ein Timeout gilt nicht als Listenende. Auswahlpulse dauern 250 ms, gefolgt von einer Neutralphase und einer begrenzten Bestätigungswartezeit. Im lokalen synchronisierten Tasten-/CAN-Mitschnitt blieben Pulse von 150–174 ms ohne neue Auswahlantwort; erfolgreiche Pulse begannen bei etwa 178 ms. Die bisherige Mindestdauer von 150 ms hing damit von der Phase des GUI-Timers ab. Tastenwiederholung verlängert den Puls nicht und wiederholt ihn nicht.
- **Hoch / Runter:** bewegen nur während die Taste gehalten wird; Loslassen stellt sofort neutral.
- **Cursortasten:** Links/Rechts fordert pro Tastendruck genau einen Zurück-/Weiter-Schritt an; Hoch/Runter bewegt während des Haltens. Tastenwiederholung löst keinen weiteren Schritt aus. Loslassen, Fokusverlust, Ausblenden, Pause und Moduswechsel neutralisieren die Eingabe; mehrere gleichzeitig gedrückte Pfeiltasten stoppen und verlangen Loslassen. Nicht belegte modifizierte Pfeiltasten und editierbare Verbindungsfelder behalten ihr normales Verhalten. Auch bei einer umbelegten Haltefunktion stoppt das Loslassen der Taste, wenn die Zusatztaste bereits vorher losgelassen wurde.

Bedienung verlangt bestätigte Übernahme. Fokusverlust, Ausblenden, Pause, Rückgabe und Moduswechsel beenden die Betätigung; eine neue Betätigung ist nötig. Ohne gültige aktuelle Auswahlmeldung sind Hoch/Runter gesperrt; bei laufender Übertragung bleibt die letzte bestätigte Grafik sichtbar. Mit Weiter oder Zurück kann die nächste Auswahlmeldung angefordert werden. Die App bestätigt die Auswahl erst nach dem empfangenen Sitzanzeige-Datenblock. Sie wählt nur Funktionen aus, die durch die verwendete Sitzkonfiguration freigegeben sind; Bewegung verlangt zusätzlich eine erkannte vollständige Grafik. Weiter/Zurück überspringt per Konfiguration ausgeschlossene Funktionen, auch an beiden Enden beim Umlauf. Alle Auswahlpulse halten Y neutral. Hoch/Runter ist für nicht zugeordnete Achsen gesperrt, auch bei Ferneingaben. Dieser Filter ändert keine Controllerkonfiguration. Fehlende oder alte Konfigurationen mit ausschließlich Namen geben keine Sitzbedienung frei. Die Offline-Demo enthält sieben ausdrücklich zugeordnete Achsen.

Bei **ICS** kommen Freigabe und Anzeigereihenfolge ausschließlich aus der frisch gelesenen Tabelle **Seating → ICS → Seat Icon Display Order** (Parameter 2020–2035). 0 bedeutet Off; andere Werte sind Positionen in der Reihenfolge, keine Zeichenmasken. Available Functions (2016–2019, 2111–2114) schließt zusätzlich fehlende oder manuelle Aktuatoren aus, auch wenn ein Symbol-Reihenfolge-Eintrag ungleich 0 vorhanden ist. Die App enthält keine feste Liste oder feste Anzahl freigeschalteter Funktionen. Eine vorhandene ICS-Tabelle hat Vorrang vor den ebenfalls enthaltenen ISM-/SM-/CxSM-Vorlagen.

Der Lesehelfer exportiert Schema 2 mit `seating_family`, booleschen `axis_enabled` und der originalen `ics_icon_order`. Bei ICS bleibt `axis_displays` leer: Die App dekodiert die empfangenen Zeichenbefehle innerhalb jedes vollständigen Sitzanzeigeblocks `0202 … 0201`, statt einem Funktionscode eine feste Grafik zuzuweisen. Dadurch kann dieselbe Funktion eine andere Grafik erhalten, ohne den Code zu ändern. Unbekannte/unvollständige Grafiken sind für Bewegungen gesperrt. Weiter/Zurück überspringt nur per Konfiguration ausgeschlossene Funktionen; eine verspätete Grafik führt nicht zum Überspringen einer konfigurierten Funktion. Während einer laufenden Übertragung bleibt die letzte bestätigte konfigurierte Auswahl sichtbar, bei gesperrter Bewegung. Eine neu bestätigte Funktion zeigt ihren konfigurierten Namen auch dann, wenn die Grafik noch aussteht. Die zwölf Auswahlen im lokalen Mitschnitt dienen als Regressionstest, nicht als Freigabeliste. Die interne normalisierte Zeichenmaske lautet **1** Lehne, **2** Kantelpfeil, **4** Sitzfläche, **8** rechte Fußstütze, **16** linke Fußstütze, **32** Liftpfeil. Kein solcher Wert wird als rohe ICS-Anzeigeposition interpretiert.

Ohne ICS-Tabelle bleibt die bisherige Auswahl innerhalb einer Modul-Familie erhalten: `AXIS_DISPLAY` (53) mit `AXIS_CHANNEL` (52), ersatzweise `SM_AXIS_DISPLAY` (1445) mit `SM_AXIS_ENABLED` (1437), ersatzweise `CXSM_AXIS_DISPLAY` (2127) mit `CXSM_AXIS_CHANNEL` (2126). Masken und Zuordnungen verschiedener Familien werden nicht kombiniert. **Axis Active** (950) ist als „NOT USED“ gekennzeichnet und besitzt keine Speicherzuordnung. Dies sind statische Konfigurationsfilter; die aktuelle Auswahl benötigt weiterhin einen vollständigen Sitzanzeige-Datenblock. Eine neu bestätigte unterstützte Auswahl löscht einen alten Timeout auch bei verspätetem Empfang, ohne Auswahlpulse fortzusetzen oder den fehlgeschlagenen Befehl zu wiederholen. Die Controllerkonfiguration wird nicht geändert.

Das Layout ist in [seat_panel.ui](seat_panel.ui) mit Qt Designer bearbeitbar; die eigenständig gezeichnete Sitzgrafik verwendet QGraphicsView. Die Zuordnung der Funktionscodes gilt für den lokal aufgezeichneten Gerätebestand, nicht allgemein für alle R-net-Sitze.

![Sitzmodus](../docs/screens/attendant-seating-de.png)

[Laufende Auswahlübertragung](../docs/screens/attendant-seat-pending-en.png): Die letzte bestätigte konfigurierte Funktion bleibt sichtbar; Bewegung ist bis zur Bestätigung gesperrt.

Links und rechts gelten aus Sicht der sitzenden Person. Im beobachteten ICS-System kennzeichnen Auswahl `2E` und Seitenmarker `02` die linke Fußablage, `2F` und `03` die rechte. Die vom Benutzer bestätigte tatsächliche Bewegung korrigiert die bisher vertauschten Ersatznamen. Konfigurierte Namen haben weiterhin Vorrang. Die Zuordnung ändert Beschriftung und Grafik, nicht die übertragenen Rohkennungen oder Bewegungsbefehle. Das beobachtete Einzelbild der linken Fußablage enthält `02/3A/34` ohne `39`; der vollständige Block reicht für ihre Markierung. Unvollständige oder widersprüchliche Bilder bleiben für Bewegung gesperrt.

[ICS-Lift](../docs/screens/attendant-ics-lift-de.png) · [Rücken](../docs/screens/attendant-ics-backrest-de.png) · [Kanteln](../docs/screens/attendant-ics-tilt-de.png) — Offline-Darstellung empfangener Zeichenbefehle mit allgemeinen Beschriftungen.

[Linke Fußablage](../docs/screens/attendant-ics-left-foot-en.png) · [Rechte Fußablage](../docs/screens/attendant-ics-right-foot-en.png) — korrigierte Seitenbeispiele, offline mit allgemeinen englischen Beschriftungen.

Am 29. November 2026 bestätigte der Benutzer erfolgreiche Links-/Rechts-Auswahl am lokalen System nach der 250-ms-Pulskorrektur. Siehe [Prüfumfang](../docs/VALIDATION.de.md#ics-sitz-nachprüfung--29-november-2026).

## Fehlerbehandlung

- Keine Übernahme vor bestätigter Modulbereitschaft und Steuerungsbestätigung.
- Keine Joystick-/Speed-Ausgabe während ausstehender Moduswahl oder nach Rückgabe.
- Frische Eingaben aus der Bedienoberfläche werden benötigt; ihr Ausbleiben führt nach 250 ms zu Neutralstellung und Rückgabe. Ein gehaltenes Touch-/Maus-Eingabeelement wird aus der laufenden Oberfläche alle 50 ms aktualisiert.
- Beim Fokuswechsel bleiben Anmeldung, Übernahme, Profil/Modus und Speed erhalten. Die Joystick-Auslenkung geht auf Neutral. Die laufende Oberfläche aktualisiert im Hintergrund ausschließlich Neutral; beim Zurückwechseln setzt erst eine neue Betätigung die Bewegung fort. Ohne frische Oberflächenaktualisierung gilt weiterhin die 250-ms-Zeitüberwachung mit Rückgabe.
- `002` als RTR ist die Power-down-Barriere: keine weitere Ausgabe bis zum nächsten Einschaltmarker.
- Schnittstellenverlust, Sendefehler, widersprüchliche Identitäten und ausbleibende Protokollbestätigungen beenden den jeweiligen Ablauf. Die Empfangsverbindung wird erneut versucht; Steuerung setzt einen neuen Einschaltzyklus voraus.
- Pro Schnittstelle ist eine Live-Instanz erlaubt. Der Sender verwendet zusätzlich dieselbe Schnittstellen-Sperre wie die dfreernet-Controllerhelfer.

Die Protokollzustände gelten für den bekannten Gerätebestand. Frühere Tests am stationären Rollstuhl bestätigten Anmeldung/Wiederstart, Übernahme/Rückgabe, direkte Moduswechsel, Sitzverstellung und die minimale Speed-Stufe. Der Benutzer bestätigte anschließend Anmeldung, Deregistrierung, Wiederaufnahme bei laufendem System und Steuerung für diese lokale Konfiguration. Fehler-/Beendigungspfade sind zusätzlich offline geprüft; dies ersetzt keine allgemeine Abnahme oder Langzeiterprobung.

## Systemtray und Steuerungspause

```sh
qt_attendant/run.sh --start-in-tray
qt_attendant/run.sh --minimize-to-tray
qt_attendant/run.sh --no-tray
```

`--start-in-tray` startet im Infobereich. `--minimize-to-tray` blendet das Fenster beim Minimieren dorthin aus. Beide Optionen sind auch im Kontextmenü des Tray-Symbols einstellbar und werden dort für spätere Starts gespeichert. Die Kommandozeilenoptionen gelten für den jeweiligen Start. `--no-tray` ignoriert die gespeicherten Tray-Einstellungen und startet sichtbar. Diagnose-/Offline-Starts verwenden gespeicherte Tray-Einstellungen nicht; für einen lokalen Test kann `--offline --start-in-tray` ausdrücklich gewählt werden.

- **Fenster anzeigen:** Fenster wieder öffnen; auch per Klick auf das Symbol.
- **In den Infobereich ausblenden:** nur das Fenster ausblenden. Anmeldung, Übernahme, Modus und Speed bleiben erhalten, der Joystick geht auf Neutral. Nach Rückkehr ist eine neue Joystick-Betätigung nötig.
- **Steuerung pausieren:** sofort neutral stellen, Bedienung sperren und bestehende Kontrolle über den bestätigten Rückgabedialog an den Fahrer zurückgeben. Das BGM bleibt angemeldet und verbunden. Eine noch laufende Übernahme wird bei ihrer Bestätigung ebenfalls zurückgegeben. Nach bestätigter Rückgabe wird das Fenster automatisch in den Tray ausgeblendet; ohne vorherige eigene Kontrolle sofort. Schlägt die Rückgabe fehl, bleibt das Fenster zur Fehleranzeige geöffnet.
- **Steuerung fortsetzen:** nach abgeschlossener Rückgabe die Bedienung wieder freigeben. Es gibt keine automatische Übernahme; dazu erneut **Übernehmen** drücken. Das Fenster wird wieder angezeigt. Modus und Speed bleiben erhalten.
- **Beenden:** Fenster bei Bedarf zur Statusanzeige öffnen und den üblichen Beendigungsablauf mit Rückgabe ausführen. X, Alt+F4 und normales Fensterschließen beenden die App nicht. Strg+C und SIGTERM verwenden weiterhin den geordneten Beendigungsablauf.

Die Steuerungspause bleibt während eines Rollstuhl-Neustarts erhalten, solange die App läuft. Sie wird beim Neustart der App nicht gespeichert. Ohne verfügbaren Systemtray bleibt das Fenster erreichbar und normales Schließen wird abgefangen. `--no-tray` bleibt eine ausdrückliche Diagnose-/Wiederherstellungsoption mit normalem Fensterschließen; verschwindet der Tray während des Betriebs, wird ein ausgeblendetes Fenster wieder angezeigt. Automatisierte Screenshots erzwingen ein sichtbares Fenster.

![Tray-Menü](../docs/screens/attendant-tray-de.png)

## Autostart bei Linux-Anmeldung

Nach dem Bauen einmal ausführen:

```sh
python3 qt_attendant/tools/install_autostart.py
```

Der Installer legt `~/.config/autostart/dfreernet-attendant.desktop` an (`XDG_CONFIG_HOME` wird berücksichtigt). Der vorhandene RELEASE-Build startet bei der nächsten Anmeldung direkt mit `--start-in-tray --minimize-to-tray`, ohne Neubau oder Passwortabfrage. Ein erst später verfügbarer Desktop-Tray wird automatisch erkannt; dann blendet die App ihr Startfenster aus. Eine vorhandene Instanz verhindert einen zweiten Emulator.

Dieser Autostart richtet die CAN-Netzwerkschnittstellen nicht ein. Sie müssen durch Linux oder zuvor mit `qt_attendant/run.sh` eingerichtet werden; bei fehlendem/inaktivem `can0` bleibt die App geöffnet und versucht die Empfangsverbindung erneut. Mit Wiederanbindungsreferenz kann ein bereits registriertes BGM am laufenden Bus geprüft werden; andernfalls benötigt der Start den nächsten gemeinsamen Einschaltvorgang. Das private Profil muss wie beim normalen Start verfügbar sein.

Nach dem Verschieben des Projekts den Installer erneut ausführen. Zum Abschalten den Eintrag in den Linux-Autostarteinstellungen deaktivieren oder diese eigene `.desktop`-Datei entfernen. `--preview` zeigt den Eintrag ohne Installation; `--mode DEBUG` wählt einen vorhandenen Debug-Build.

## Privates Profil

Ohne Optionen sucht die App zuerst nach `enrollment.json` im Qt-Anwendungskonfigurationsverzeichnis, unter Linux gewöhnlich `~/.config/LocalRNet/qt_attendant/`. Fehlt sie dort, verwendet der lokale Build `build/attendant-enrollment-tables.json`. Das vorhandene lokale Profil reicht hier für den Start ohne Optionen aus.

Das Profil enthält Identität, Kennbytes, vier erwartete Gegenstellen, vollständige Geräteidentitäten und die aufgezeichneten Tabellen. Fehlende oder ungültige Profile führen vor dem Öffnen der CAN-Verbindung zum Abbruch. Die frühere separate Identitätsdatei ist nicht mehr erforderlich.

Ein Profil aus privaten Originalmitschnitten erzeugen:

```sh
python3 qt_attendant/tools/build_enrollment_profile.py insys.txt startup.log \
  --output build/attendant-enrollment-tables.json
```

`startup.log` muss einen vollständigen passenden Identitätsblock enthalten. Das Werkzeug überschreibt kein abweichendes vorhandenes Profil. Profile, Originalmitschnitte, Konfigurationen und lokale Auswertungen gehören nicht in Git und werden nicht mitinstalliert.

## Wiederanbindung bei bereits laufendem System

Eine Referenz aus einem erfolgreichen normalen Start des registrierten Original-BGM ergänzen:

```sh
python3 qt_attendant/tools/resume_reference.py \
  --profile build/attendant-enrollment-tables.json \
  --capture ctrlsys.txt --in-place
```

Das Werkzeug verlangt passende vollständige Identitätsblöcke aller fünf Slots, die neun erfolgreichen Slot-0-POP-Abfragen und bestätigte Bereitschaft aller Geräte. Es ergänzt `resume_reference`, erhält eine private `-before-resume.json`-Sicherung und überträgt nichts auf CAN. Profil und Mitschnitt bleiben privat. Der normale Profilgenerator bleibt unverändert; die Referenz ist optional.

Beim App-Neustart am laufenden Bus wird zuerst der wiederholte Fahrer-Heartbeat mit dem Profil verglichen. Danach liest die App C8/C9-Kennungen der vier Gegenstellen über die bekannte Identifikationsadressierung 78F/2F, prüft deren Slot-Zuordnung und führt den bekannten Slot-0-Konfigurations-Lesedialog aus. Ohne zusätzliche Option müssen die beiden undekodierten Parameterwerte, Flags und die Zuordnung zu Profil 8 genau der Referenz entsprechen. Für das separat geprüfte CJSM2-Profil kann `resume_reference.verify_jsm_registration: true` gesetzt werden. Dann bleiben Gerätekennungen, Flags und Profil 8 strikt; zusätzlich werden Produkt-ID 2 des JSM in Slot 1 und 28 Bytes EEPROM ab `0x01A8` gelesen. Geprüft werden JSM-Slot 1, Modulzahl 5, PM-Slot 3, Vendor-Slot 2 und die acht Netzwerk-Anmeldebytes gegen `announcement_keys`. Die zwei undekodierten Konfigurationswerte dürfen dabei abweichen; im beobachteten System ändern sie sich trotz unveränderter Registrierung. Der Pfad setzt nur den flüchtigen Lesezeiger (`ODI 0x100`) und liest DWORDs (`0x104`); er schreibt keine EEPROM-Daten. Er ist auf dieses geprüfte Layout und diese Gerätezuordnung beschränkt, wird nicht vom allgemeinen Referenzwerkzeug automatisch aktiviert und verwirft konkurrierende Programmer-Anfragen. Die Referenz für diese lokale Installation wurde aus dem Originalmitschnitt gewonnen und ergänzt.

Erst dann erscheint **„Registriertes BGM aktiv; Übernahme ist möglich“**. Die Anmeldeprüfung selbst sendet weder Identitätsblöcke noch Initialtabellen, Bereitschaftsresets, Profilwahl oder Joystickwerte. Nach dem anschließenden Konfigurationslesen fordert der normale App-Start einmalig die Übernahme im gespeicherten Modus an; die bestätigte PM-Antwort bleibt erforderlich. Manuelle Übernahme und Rückgabe bleiben über die Taste möglich. Die Prüfung läuft einmal pro Wiederverbindung und beendet beim Abbruch einen geöffneten POP-Lesezugriff, sofern die Verbindung verfügbar ist. Abweichende Geräte, unbekannte Konfiguration oder ein anderer aktiver Slot-0-Sender sperren die Bedienung. Ein neues `00C` bricht die Wiederanbindung ab und startet den normalen Einschaltpfad.

Offline-Vorschau der Wiederanbindungsprüfung (synthetische Schnittstelle):

![Registered resume](../docs/screens/attendant-registered-resume-de.png)

Der Benutzer hat die Wiederaufnahme und Steuerung am bestehenden System als funktionierend bestätigt. Die Wiederanbindung bleibt experimentell und auf die geprüfte Gerätezuordnung und Konfigurationsreferenz begrenzt; die Bestätigung gilt nicht allgemein für andere Systeme oder Firmwarestände.

## Diagnose und Offline-Prüfung

Die [CJSM2-EEPROM-Dokumentation](../docs/EEPROM.de.md) beschreibt den gesonderten Rohspeicher-Leseversuch, den Vergleich der anmeldungsbezogenen Felder und seine Grenzen. Das automatische Konfigurationslesen des BGM verwendet Repository-Dateien und führt diesen EEPROM-Versuch nicht aus.

```sh
qt_attendant/run.sh --offline
qt_attendant/run.sh --observe
qt_attendant/run.sh --play-capture aufnahme.log
```

Offline-Wiedergabe eines synthetischen Mitschnitts:

![Widgets playback](../docs/screens/attendant-widgets-playback-de.png)

`run.sh` überspringt die Netzwerkeinrichtung bei `--offline`, `--observe`, Wiedergabe und Hilfe-/Versionsabfragen sowie automatisierten Oberflächenprüfungen. Für `--observe` muss der Adapter bereits aktiv sein.

`--offline` öffnet keine CAN-Schnittstelle und aktiviert die lokale Simulation. `--observe` liest ausschließlich mit und sperrt die Bedienung. Wiedergabe ist vollständig offline. Weitere Diagnoseoptionen sind `--registration-only`, `--interface NAME`, `--enrollment-profile DATEI` und `--language de_DE|en_US`. `--initial-enrollment` erzwingt eine Erst-Anmeldung für genau einen Einschaltvorgang; beim normalen Start wird diese Entscheidung vom beobachteten Systemdialog abhängig gemacht. Die alten Freigabeoptionen `--can-tx` und `--experimental-enrollment` sind nicht mehr nötig.

```sh
scripts/test.sh
```

Die Einrichtung von can0/can1 und die Startreihenfolge werden mit simulierten `ip`-/`sudo`-Befehlen geprüft. Weitere Tests verwenden Modellzustände, gespeicherte Mitschnitte, die Offline-Oberfläche oder einen absichtlich ungültigen Schnittstellennamen. Es gibt keine Integrationstests gegen einen angeschlossenen Rollstuhl. Private Mitschnittprüfungen werden bei fehlenden Dateien übersprungen. Der Unterprojektbuild benötigt Qt Widgets, Bluetooth, 3DCore/3DRender/3DExtras, LinguistTools und Qt Test; siehe [Hauptprojekt-Abhängigkeiten](../docs/DEVELOPMENT.md).

Passive eigene Aufzeichnungen sind weiterhin möglich:

```sh
qt_attendant/tools/capture.sh startup can0 60
```

Die Aufnahme bleibt im ignorierten Verzeichnis `build/attendant-captures/`. Sie startet keinen Sender.

## Optionale BLE-Fernsteuerung

Mit **BLE aktivieren** im BGM-Hauptfenster lässt sich der authentifizierte BLE-Dienst in der laufenden Sitzung ein- und ausschalten. Daneben erscheinen Sichtbarkeit, Authentifizierung, aktive Fernsteuerung und Fehler. Beim Ausschalten wird die Verbindung getrennt und bei aktiver Fernsteuerung die Rückgabe angefordert. `qt_attendant/run.sh --ble` aktiviert BLE bereits beim Start. `qt_attendant/run.sh --ble-print-key` zeigt den privaten Verbindungsschlüssel und beendet sich vor CAN-/Bluetooth-Zugriff. Auch das Tray bietet **BLE-Verbindungsschlüssel anzeigen**. Mit `--ble-key-file DATEI` wird eine eigene Schlüsseldatei gewählt; bei Start und Anzeige dieselbe Datei verwenden. Die optionale Autostart-Installation unterstützt `--ble`.

Mit `--ble-adapter ADRESSE` kann BGM einen bestimmten lokalen Bluetooth-Adapter auswählen. Die gespeicherte Qt-Einstellung `ble/adapter` verwendet dieselbe MAC-Adresse. Ohne Vorgabe gilt die Qt-Standardauswahl.

Die **native Android-Studio-App ist ein getrenntes Kotlin-/Gradle-Projekt** unter [`android_bgm_remote/`](../android_bgm_remote/README.de.md), ohne Qt-/NDK-Abhängigkeit. [`qt_bgm_remote/`](../qt_bgm_remote/README.md) enthält einen separaten Linux-Entwicklungsclient. Der Linux-Server benötigt Qt Bluetooth, BlueZ, einen Peripheral-fähigen Adapter und eine authentifizierte Kopplung per Zahlenvergleich/Passkey über den Desktop-Agenten.

Android verwendet die vorhandenen BGM-Pfade für bestätigte Übernahme/Rückgabe, Modus, Speed, Joystick und Sitzachsenwahl. Eine Verbindung übernimmt niemals automatisch. Lokale Rückgabe/Pause bleibt verfügbar; Ferneingaben verfallen unabhängig von lokalen UI-Heartbeats. Eingabe-, Status- oder Verbindungsverlust neutralisiert und fordert Rückgabe an. Fortsetzen übernimmt nicht automatisch. Das Original-BGM muss bei Verwendung seiner emulierten Kennung abgeklemmt sein. Siehe [Einrichtung](../android_bgm_remote/README.de.md) und [Protokoll](../docs/BGM-BLE-PROTOCOL.md). Offline-Prüfungen bestätigen keine reale BLE-/CAN-Kompatibilität.
