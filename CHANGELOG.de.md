# Änderungen

[English](CHANGELOG.md) | [Deutsch](CHANGELOG.de.md)

## Unveröffentlicht

- Nach Wiederkehr der CAN-Verbindung die bestehende BGM-Anmeldung prüfen. Danach lässt sich die Steuerung ohne Rollstuhlneustart erneut übernehmen.

- Den BGM-Batteriebalken an der eingestellten Warnschwelle blinken lassen. Bei aktiviertem Akku-Alarm ertönt zu Beginn der Warnung ein lokaler Systemton.
- Eine logarithmische Tachoskalierung von 0 bis 13 km/h ergänzen und Trip und Gesamtstrecke aus CAN-Meldungen anzeigen. Der km/h-Wert stammt direkt aus dem lokal kalibrierten CAN-Signal.

- Einheitliche runde Schäfte und flache Dreiecksspitzen für alle Bewegungspfeile in BGM und FreeCAD verwenden. Der mittige Beinstützenbogen hat in beiden Modellen zwei Spitzen.

## 2.0.2 — 13. Dezember 2026

- Die BGM-Sitzgalerie aktualisieren und die von der installierten Dokumentation verwendeten Screenshots mitliefern.

## 2.0.1 — 13. Dezember 2026

- Maus- und Touch-Gesten zum Fahren müssen in BGM und beiden Fernsteuerungen im sichtbaren Joystick-Kreis beginnen. Ein Druck außerhalb bleibt auch beim Hineinziehen neutral. Unter Qt kann die Maus eine aktive Touch-Geste weder bewegen noch beenden.
- Den mittigen Beinstützenpfeil in der BGM-3D-Ansicht mit einer Spitze an beiden Enden darstellen.

## 2.0.0 — 12. Dezember 2026

- Den editierbaren FreeCAD-Sitz als Quelle für 15 eingebettete CAD-Flächennetze verwenden. FCStd-/STEP-Dateien, Makros und Geometrie-/Bearbeitbarkeitsprüfungen bereitstellen; FreeCAD wird zur Laufzeit nicht benötigt.
- Alle Bewegungspfeile rot und mit Lift-Schaft-/Spitzenstärke darstellen. Lift/Beinlänge mittig, Kanteln/Fußablagen als Viertelkreise um die Hinterkante, Rücken links aus Sitzperspektive mit Radius halbe Rückenlänge und 0–110°. Engere Streben und genau einen mittigen Beinstützenpfeil im Uhrzeigersinn verwenden.
- Wiederverwendbares VTracer-PNG-zu-SVG-CLI mit rekursiver Verarbeitung, Vektor-Transparenzmasken, Farb-/Glättungs-/Detailparametern, atomarer Ausgabe und unabhängigen Inkscape-Prüfungen ergänzen.
- Deutsch-/englischsprachige Dokumentation und Offline-Bildergalerien erneuern. Native Anwendungen und Android auf 2.0.0 setzen (Android-versionCode 3).

- Gesamte BGM-Hauptoberfläche in einer gemeinsamen Qt-3D-Szene darstellen, einschließlich Joystick, Softkeys und räumlichem Sitz. Widget-Eingaben und Screenshots erhalten; Qt-3D-Abhängigkeiten für lokale Builds und CI ergänzen.
- Sitzkamera um 40° drehen, Rücken und Sitz mit gleichmäßigem Abstand ausrichten, Kanteln um die hintere Sitzkante zeigen sowie Bewegungsrichtung und einzelne Pfeilspitzen korrigieren. Beinlänge verwendet nur Hoch-/Runter-Pfeile.
- Schmalen zehnteiligen Batteriebalken oben zwischen Warnblink- und Lichttaste ergänzen: Rot/Gelb/Grün bis zum empfangenen Füllstand, darüber grau. PM-Prozentwerte passiv auswerten und bei veralteten Daten, Ausschalten oder Verbindungsverlust leeren.
- Fahr-Richtungstasten mit langsam ansteigendem Ausschlag unterstützen; Sitz-Auswahltasten während der vorübergehenden Deaktivierung fokussierter Buttons erhalten. Alle Hotkey-Hinweise hellblau und fett darstellen, passende Zeichen in Wörtern unterstreichen.

## 1.5.2 — 6. Dezember 2026

- Linux-BGM auf Qt Widgets/Designer und QGraphicsView umstellen: kompaktes CJSM2-Layout, senkrechte Symbol-Softkeys mit Hotkey-Hinweisen unten und gemeinsame größenveränderliche Fahr-/Sitzfläche. Aktuelle Bilder beider Ansichten in die README aufnehmen.
- Lokale Einstellungen mit vier Reitern ergänzen: Anzeige, alle 16 Hotkeys, Softkey-Belegungsübersicht und Sitzbeschriftungen. Fensterposition/-größe und eigene Namen speichern. M/S/Komma als Standard ohne Strg verwenden; passende Labelzeichen unterstreichen, andere Kürzel rechts ergänzen und eigene ältere Belegungen erhalten.
- Beim normalen Live-App-Start nach bestätigter Anmeldung und frischem abgeschlossenem Konfigurationslesen einmalig die Übernahme im zuletzt bestätigten Fahr-/Sitzmodus anfordern. Profil-/Modusbestätigung, Neutralstellung und Pause bleiben erforderlich; nach Rückgabe, Fehler oder Pause keine Wiederholung. Diagnosemodi übernehmen nicht automatisch.
- Wiederaufnahme am laufenden System optional durch bekannte CJSM2-EEPROM-Anmeldeanker absichern. Gerätekennungen, BGM-Flags und Profil 8 bleiben strikt; veränderte undekodierte POP-Werte verhindern die Wiederaufnahme dann nicht mehr. Keine Neuregistrierung oder EEPROM-Datenschreibzugriffe bei dieser Prüfung.
- Konfigurierte Profil-/Modus-/Achsennamen frisch lesen und die Bedienung bis zum vollständigen Lesen und bestätigter Zugriffsfreigabe sperren. Zwischenspeicher an das private Geräteprofil binden; Lesen beim Ausschalten abbrechen.
- Sitzfunktionen nach tatsächlicher ICS-Verfügbarkeit und Symbolreihenfolge beziehungsweise zusammengehörigen Axis-Display-/Channel-/Enabled-Feldern filtern. Bilder aus vollständigen CAN-Zeichenblöcken dekodieren, bestätigte Auswahl beim Transfer erhalten und Vorwärts-/Rückwärtsumlauf auch bei geklemmten Endpunkten begrenzen. Auswahlpulse mindestens 250 ms halten.
- Linke/rechte Fußablagen aus Sitzperspektive korrekt zuordnen und beide vollständigen individuellen Zeichenblöcke auch ohne Primitive 39 erkennen. Unbekannte, unvollständige oder widersprüchliche Bilder sperren Bewegungen. Halte-/Loslass-, Mehrtasten-, Wiederholungs- und Fokusregeln auch bei umbelegten Sitz-Tasten erhalten.
- Konfigurierte Kurz-/Halte-Softkeys und Speed-Schrittweite verwenden. Licht-/Blinkeranforderungen nur bei bestätigter Übernahme senden; nicht unterstützte Funktionen lösen keinen Ersatzbefehl aus. Gedruckte Beispielnamen/Grafiken sind keine Konfigurationsfreigabe.
- Authentifizierte optionale BLE-Bedienung und ein getrenntes natives Android-Studio-Projekt bereitstellen; Qt-Remote bleibt Linux-basiert. Pairing-Fristen und BlueZ-Zustände behandeln, Eingabe-Timeouts und lokale Rückgabe erhalten sowie Fußablagenbezeichnungen im Android-/Qt-Client korrigieren.
- Beschreibbare zugeordnete Parameter mit validierten Rohwerteditoren freigeben, leere gefilterte Ansichten erklären und überholte Filter nach dem Lesen entfernen. Schreibziele durch frischen Basisvergleich auf Knoten 2/3 bestimmen; nach bestätigtem Schreiben keine automatische Download-/Commit-Wiederholung und getrennte Rückleseprüfung.
- CJSM2-EEPROM-Organisation, Leseprotokoll, BGM-Anmeldevergleich, Grafikreferenzen und abgelehnte ROM-Versuche deutsch/englisch dokumentieren. Optionale PDF-Sitzbilder nur lokal importieren; öffentliche Bilder verwenden eigene Vektorgrafik. Mitschnitte, persönliche Konfigurationen, EEPROM-Abbilder und importierte Fremdgrafiken bleiben außerhalb von Git.
- Native Offline-Suite auf 32 Testziele erweitern und sichtbare Änderungen mit Qt-Aufnahmen prüfen. Hardware-Beobachtungen und nicht ausgeführte Live-Prüfungen sind im Teststand getrennt dokumentiert.

## 1.5.1 — 27. November 2026

- Klar dokumentieren: Das originale BGM muss vor dem Start des Emulators vom R-net-Bus abgeklemmt sein und während des gesamten Betriebs abgeklemmt bleiben; beide verwenden dieselbe aufgezeichnete Modulkennung und denselben Slot.
- Fenster, Tray und Starter „R-Net Control“ / „R-Net Steuerung“ nennen. Ein gemeinsames Joystick-Symbol für Fenster, Taskleiste und Tray sowie ein passendes SVG-Desktopsymbol verwenden. Benutzerbestätigung von Anmeldung, Deregistrierung, Wiederaufnahme und Steuerung am lokalen System dokumentieren.
- Bereits registriertes BGM beim App-Start am laufenden CAN durch begrenzte Kennungs-/Slot- und Konfigurationsabfragen prüfen und aktivieren. Diesen Pfad ohne Erst-Anmeldung, Bereitschaftsreset oder automatische Übernahme ausführen. Private Referenzextraktion, Abbruchbehandlung und Offline-Prüfungen ergänzen. Der Benutzer hat Wiederaufnahme und Steuerung am bestehenden System bestätigt.
- Normales Schließen des BGM-Fensters in den Tray führen; vollständiges GUI-Beenden im Tray-Kontextmenü belassen. Bei Steuerungspause nach bestätigter Rückgabe ausblenden, bei Fortsetzen ohne Übernahme wieder anzeigen und verzögerte Tray-Verfügbarkeit beim Login berücksichtigen. Benutzer-Autostartinstaller für die vorhandene Programmdatei und Offline-Regressionstests für Schließen/Pause/Start ergänzen.
- Den BGM-Einschaltablauf abbilden: den gemeinsamen `00C`-Dialog für die Geräteerkennung nutzen; ohne Wiederanbindungsreferenz auf Einschalten warten, statt Anmeldeblöcke in den laufenden Bus zu senden. Klare Neustartanweisung anzeigen, anfängliches Socket-Aufräumen von echtem Verbindungsverlust unterscheiden und die Modulteilnahme bei Steuerungspause im Tray erhalten. Offline-Regressionstests ergänzen.
- Optionalen Tray-Start und Minimierung mit gespeicherten Einstellungen, sichtbarer Rückfallebene bei fehlendem Tray und einer Steuerungspause im Tray ergänzen. Die Pause gibt die Kontrolle zurück, ohne das angemeldete BGM zu trennen; Fortsetzen verlangt eine neue ausdrückliche Übernahme. Geordnete Rückgabe beim Beenden auch aus dem ausgeblendeten Zustand erhalten. Offline-Prüfungen für Tray, Pause und neutrale Hintergrundeingaben bei ausgeblendetem Fenster ergänzen.

## 1.5.0 — 27. November 2026

- Linux-R-net-Begleitsteuerung `qt_attendant` mit bestätigter Anmeldung/Bereitschaft, Übernahme und Rückgabe, Fahr-/Sitzmodus im Profil 8, vollem Joystick-Ausschlag und unabhängiger Speed-Regelung von 0–100 % für den aufgezeichneten Gerätebestand ergänzen.
- Ohne Optionen mit geprüftem privatem Anmeldeprofil starten. Der Starter richtet `can0` und `can1` mit 125000 Bit/s ein, erhält korrekt aktive Schnittstellen, beachtet Sendersperren und verändert bei Offline-/Diagnosestarts keine Netzwerkeinstellungen.
- Anmeldung, Übernahme, Modus und Speed beim Fokuswechsel erhalten und den Joystick neutral stellen. Nach Rückkehr eine neue Betätigung verlangen; unabhängige Eingabezeitüberwachung, Power-down-Barriere und Bestätigungsfristen beibehalten. Fensterschließen, SIGINT und SIGTERM fordern vor dem Beenden die bestätigte Rückgabe an.
- Eigenständigen `qt_iredit` mit englischer/deutscher Oberfläche, nativer RnIR3-/JSON-Bearbeitung, Pronto-Hex-Prüfung, zwei Signalplätzen, Rückgängig/Wiederholen und Ein-/Ausklappen des Baums ergänzen. Vorhandene Menüdaten erhalten; die R-net-Signalumrechnung bleibt experimentell.
- Beide Unterprojekte auf Deutsch/Englisch dokumentieren, Offline-Protokoll-/Oberflächen-/Starterprüfungen und Qt-Quick-Abhängigkeiten für CI ergänzen sowie private Anmeldeprofile und Originalmitschnitte ausschließen. Die neuesten Start-/Beendigungs-/Fokus- und Schnittstelleneinrichtungsänderungen sind offline geprüft; ein gemeinsamer Live-Nachtest steht aus.

## 1.4.2 — 23. November 2026

- Anschluss eines Linux-PCs oder Raspberry Pi über SocketCAN-Hardware mit Signalzeichnung, Schnittstelleneinrichtung, Empfangsprüfung und Fehlersuche erklären. Galvanische Trennung von CAN-Signalen und CAN-seitiger Versorgung voraussetzen; Steckerpositionen ausdrücklich als nicht verifiziert kennzeichnen.
- Systemtimer, Leistungsmodul-Protokolle und Diagnoseansichten mit Offline-Qt-Prüfungen ergänzen.
- Grafische OEM-Programmer- und IRConfigurator-Starter mit gemeinsamer Startsperre, vorbereiteter Laufzeit und getrennten Programmprotokollen ergänzen.
- Download-Fristen der bekannten Wine-DLL und OEM-/Factory-EXE in separaten, SHA256-geprüften Kopien verlängern; Upload-Fristen und installierte Originale erhalten. Offline-Patch-Prüfungen und Ergebnisse mit verzögerten Bestätigungen dokumentieren.
- Vorhandene MinGW-Laufzeitabhängigkeiten für den originalen IRConfigurator bereitstellen. Proprietäre Binärdateien, persönliche Konfigurationen und Mitschnitte bleiben ausgeschlossen; dies bestätigt keine allgemeine Controller- oder Raspberry-Pi-Kompatibilität.

## 1.4.1 — 22. November 2026

- `--factory-exe` erzeugt eine separate Factory-fähige Kopie des unterstützten OEM-Programmers mit SHA256-Prüfung von Quelle und Ergebnis. Originaldatei erhalten und unbekannte Zieldateien ablehnen.
- Anwendungsstufe von 2 auf 3 anheben und für Wine-Kompatibilität den klassischen MFC-Dateidialog wählen; `DONGLE=Dealer|OEM|Factory` bleibt separat wählbar.
- Offline-Patch-Prüfungen und Stufentest mit extrahierten Instruktionen ergänzen. Generic Factory, Dateianhebung, Speichern unter und erneutes Öffnen einer privaten Datei im isolierten Wine-Profil mit UDP-Replay bestätigt; kein physischer CAN-Zugriff und keine Controller-Schreibvorgänge. Proprietäre Binärdateien bleiben ausgeschlossen.

## 1.4.0 — 22. November 2026

- Optionale PE32-FTD2XX-DLL und nativen UDP-/SocketCAN-Proxy für eine vorhandene OEM-Programmer-Installation unter Wine ergänzt; CUSBMsg lokal verarbeiten und CCANMsg in beide Richtungen weiterleiten.
- Extended-CAN-IDs, RTR-Kennzeichen, Frames ohne Nutzdaten, fragmentierte Schreibaufrufe und Dreier-Bursts erhalten; dauerhafte Sendesperre nach Power-Off beibehalten.
- `DONGLE=Dealer|OEM|Factory` mit passenden EEPROM-CRCs, OEM als Standard und Ablehnung ungültiger Profile vor dem Transportstart unterstützen.
- Repository-Knoten durch den Original-Programmer suchen lassen, statt die Initialisierung auf Knoten 0 festzulegen; separate Laufzeitkopie und Protokolle pro Lauf verwenden.
- Offline-Tests für DLL, Transport und Profile sowie optionale Absturzaufzeichnung ergänzt. Proprietäre Binärdateien und Programmer-EXE-Patches sind ausgeschlossen.

## 1.3.1 — 17. November 2026

- Englische und deutsche Bildschirmfotos der aktuellen Oberfläche erneuern; Über-Dialog für vollständig sichtbaren Text vergrößern und R-Net-Datum in der Statusleiste lesbar halten.
- Qt-Designer-Uhrdialog mit laufender Host- und R-Net-Uhrzeit samt Datum, Host-zu-R-Net-Schaltfläche und bearbeitbarem R-Net-Ziel ergänzt; beide Uhren verwenden in beiden Sprachen das 24-Stunden-Format.
- Werkzeuge → Entfernung zeigt Gesamt- und Tripstrecke live an und kann beide Zähler mit den ursprünglichen CAN-Nachrichten ohne Nutzdaten zurücksetzen. Eine passende Rückmeldung bestätigt das Löschen; beliebige Streckenwerte lassen sich nicht setzen.
- Einen gemeinsamen CAN-Socket für Live-Anzeige, Uhr, Entfernung, Herz und Monitor eingeführt; ein zentraler Thread sendet Nachrichten aus einer Warteschlange.
- Überflüssige Stillstandsabfragen bei Uhr und Entfernung entfernt. Das Schreiben der Controllerkonfiguration benötigt weiterhin eine eigene Freigabe und Stillstandsbestätigung.

## 1.3.0 — 15. November 2026

- Aktuelle R-Net-Uhrzeit aus Time-of-Day-Frames in der Statusleiste anzeigen; nach Bestätigung einmalig auf die Computerzeit stellen und per CAN-Rückmeldung prüfen.
- R-Net-Datum neben der Uhrzeit anzeigen: bei Übereinstimmung mit dem Host grün, sonst rot. Uhrzeit je nach absoluter Abweichung vom Host grün, orange oder rot markieren.
- Optionale Einrichtung der CAN-Schnittstelle beim Start mit einstellbarer Bitrate nach Bestätigung des Starthinweises ergänzt.
- CAN-Zähler rechtsbündig mit Leerzeichen statt führenden Nullen anzeigen.
- CAN-Tabellenspalten per Kopfzeile auf- und absteigend sortieren; Reihenfolge beim Empfang und nach Neustart erhalten.

## 1.2.2 — 14. November 2026

- Gemeinsame CAN-Zähltabellenklasse für Mitschnitt und passive Systemtests eingeführt.
- Achtstellige Zähler, mittlere Frequenz in Hz oder Abstand in ms sowie Symbolschalter für Verlauf/Zählung und Hz/ms in beiden CAN-Bereichen ergänzt.
- Spaltenbreiten und -reihenfolge jeder CAN-Tabelle, beide Ansichtsoptionen, Größe und Position der Systemtests sowie den Gruppenbaum-Trenner speichern und wiederherstellen.

## 1.2.1 — 13. November 2026

- Fortlaufenden CAN-Mitschnitt neben Details und Vorgangsprotokoll anzeigen; Fenstergrößen getrennt einstellen.
- Verlauf und gruppierte Zählung für den passiven CAN-Mitschnitt ergänzen.
- Passive CAN-Live-Ansichten für alle zehn Menüpunkte unter Werkzeuge → Systemtests ergänzen.
- Breite des CAN-Fensters und der CAN-Tabellenspalten einstellbar machen; Fensterbreite speichern.

## 1.2.0 — 13. November 2026

- Einstellungen für bevorzugten Monitor und maximierten Start entfernt; Fensterposition, Größe und Maximierungszustand wiederherstellen und die Startwarnung auf demselben Bildschirm öffnen.
- Die unteren Fenster für Details und CAN-Mitschnitt mit sichtbarem Trenngriff höhenverstellbar gemacht; Trennerposition speichern.
- Fortlaufenden passiven CAN-Mitschnitt unter der fixierten Berechtigungsspalte ergänzt, mit automatischer Neuverbindung und begrenzter Anzeigehistorie.
- Zweisprachige Startwarnung um Verletzungsgefahr und mögliche Zerstörung von Motoren oder Steuerungselektronik ergänzt; Illustration eines kranken Rollstuhls hinzugefügt.
- Profiltabellen auf profilbezogene Parameter begrenzen; passende ungelesene Werte bleiben grau.

## 1.1.0 — 12. November 2026

- Ausstehende Spaltenlayouts aller Ansichten auch beim schnellen Ansichtswechsel erhalten.
- Das Startskript baut bei neueren Quelldateien neu, damit keine veraltete Oberfläche gestartet wird.
- Veraltete Qt-Testmakros ersetzt und die GCC-Einrückungswarnung im Katalog-Lader behoben.
- Version in Fenstertitel und Startwarnung ergänzt; Hilfe am rechten Ende der Menüleiste platziert.

## 1.0.0 — 12. November 2026

- Spalteneinstellungen für alle Tabellenansichten getrennt speichern, laden und zurücksetzen.
- Im Über-Dialog Name, Kontaktadresse, aktuelle Version und GitHub-Projektlink anzeigen.
- Veränderte Spaltenbreiten und -reihenfolgen automatisch sichern, auch beim schnellen Schließen der App.

## 0.2.2 — 12. November 2026

- Dritte Parameteransicht nach Katalogmodulen ergänzt.
- Katalogeinheit, Skala und Rohwertgrenzen nach dem Wert zusammengefasst; farbige Berechtigung rechts fixiert.
- Lange Spaltentitel zweizeilig dargestellt.

## 0.2.1 — 12. November 2026

- F1-Parameterhilfe mit eingebettetem Katalogtext gemäß der Anleitung „R-net PC Programmer“ ergänzt.
- Modul und Gruppe in der Profiltabelle anzeigen, um gleich benannte Parameter verschiedener IDs zu unterscheiden.
- Katalogeinheit, Skalierungspaar und numerische Rohwertgrenzen ohne ungeprüfte Umrechnung in der Profiltabelle anzeigen.

## 0.2.0 — 12. November 2026

- Umschaltbare Kategorien- und Profilansicht ergänzt: links Allgemein oder Profil 1–8 auswählen, rechts nur deren Parameter anzeigen.

- Sichtbar ausgeschalteten Warnblinker vor Start bestätigen, Zyklus bei verlorenem CAN-Empfang stoppen und gespeicherte Aktivierung beim Start nicht fortsetzen. Ein passiver 31-Minuten-Test zeigte, dass die Umschaltbefehle das Abschalten nicht verhindern.

- Eigenständig erstellten Code unter GPL-3.0-only gestellt; abgeleiteten Katalog und weitere Inhalte Dritter ausdrücklich ausgenommen.

## 0.1.0 — 2026-11-11

- Erster privater Git-Quelltextstand; Anwendungsversion und zweisprachige Dokumentation angeglichen.
- Intervall und Dauer des Warnblinkers in Sekunden eingestellt, Lichtzustand als Symbol angezeigt und Einstellung für reine Symbol-Werkzeugleiste ergänzt.
- Persönliche Controller-Referenzdaten, Mitschnitte, Sicherungen und generierte Builds bleiben außerhalb von Git.

### Frühere Entwicklungsarbeiten


- Permanentes Dongle-Statusfeld in Berechtigungsfarben ergänzt. Separate Lichttest-Warnung und Bestätigung entfernt; fälliges Blinken startet bei wiederkehrendem Heartbeat sofort statt nach einem weiteren Intervall. Fehlenden CAN-Empfang im Status anzeigen.
- Live-Signal konfigurierbar gemacht (Ja/Nein, Intervall, Dauer; Standard 300/60 Sekunden), erster Zyklus sofort und Bestätigung je neuer Sitzung. Ungelesene Parameter optional grau, Standard Händler und OEM-/Werk-Warnungen für die Sitzung ergänzt. Der beobachtete Zyklus verhinderte den Rollstuhl-Ruhezustand nicht zuverlässig.
- Ausdrücklich startbaren Fünf-Minuten-Warnblinkertest ergänzt: beim Start aus, paarweise Umschaltung, Heartbeat-/Busy-Prüfung, Ende beim Schließen und keine Parameteränderung; Wachhaltewirkung unbestätigt.
- Passiven Heartbeat nach USB-/Schnittstellenwechsel wiederhergestellt, ausgeschaltete Schnittstelle gemeldet und abschaltbare Linux-Schlafsperre für die App-Laufzeit ergänzt.
- Katalog- und Ressourcentabellen in SQLite gespeichert; Datei → RND-Katalog importieren… mit geprüftem Transaktionsimport in eine neue SQLite-Datenbank ergänzt.
- Geprüfte Projektressourcen für nativen Start, Menüs, Katalog, Einstellungen und Controller-Hilfsprogramme eingebettet; verschiebbares lokales Programmverzeichnis ergänzt.
- Native Anwendung und Programmdatei in **dfreernet — Dongle free R-Net Programmer** umbenannt.
- Kurze, eindeutige Titelleiste: `dfreernet` beziehungsweise `Dateiname — dfreernet`.
- Vorhandene Qt-Einstellungen beim ersten Start unter dem neuen Namen erhalten.
- Aktuelle README statt chronologischer Notizen im Hauptverzeichnis; bisherige Berichte unter `docs/history/` erhalten.
- README, Bedienung, Entwicklung, Teststand und Änderungen auf Englisch und Deutsch dokumentiert, einschließlich der rudimentären Erprobung am **Permobil T5 VS**.
- Dauerhafte Einstellungen in vertikalen Reitern und passive pulsierende CAN-Herz-Anzeige rechts in der Statusleiste ergänzt.
- Startwarnung, typisierte Rohwerteditoren, Berechtigungsanzeige, Sicherungen und begrenzte Schreib-/Rückleseprüfung aus dem bisherigen Entwicklungsstand erhalten.

Dies ist eine Entwicklungsversion, keine allgemein validierte Veröffentlichung.
