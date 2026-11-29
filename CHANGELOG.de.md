# Änderungen

[English](CHANGELOG.md) | [Deutsch](CHANGELOG.de.md)

## Unveröffentlicht

- Den vom Benutzer bestätigten erfolgreichen lokalen Links-/Rechts-Sitztest nach der 250-ms-Pulskorrektur dokumentieren (29. November 2026). Dieselbe Mindestpulsdauer im nativen Android-Navigator verwenden; Grenzen der Offline-/Client-Prüfungen erhalten. Rohe CAN-/Tastenmitschnitte und Controllerkonfigurationen bleiben privat.

- Sitz-Auswahlpulse mindestens 250 ms aktiv halten. Ein synchronisierter Tasten-/CAN-Mitschnitt zeigt ausbleibende Antworten auf kürzere Pulse, deren Dauer bisher von der Phase des 50-ms-GUI-Timers abhing. Regressionstest mit Empfänger-Entprellung für beide Richtungen und alle Timerphasen ergänzen; ein Schritt je Tastendruck und Stoppen bei fehlender Antwort bleiben erhalten.

- ICS-Sitzfunktionen zusätzlich zur Symbol-Reihenfolge anhand der tatsächlichen Available Functions begrenzen. Letzte bestätigte konfigurierte Auswahl während der Übertragung beibehalten; verspätete Grafiken überspringen keine konfigurierte Funktion mehr. Cursortasten für die Sitzbedienung ergänzen: Links/Rechts einmal je Tastendruck, Hoch/Runter während des Haltens, neutral bei Loslassen/Fokusverlust und keine erneute Aktivierung durch Tastenwiederholung.

- BGM-Sitzbedienung für das aufgezeichnete ICS-System korrigieren: Seat Icon Display Order statt fremder ISM-Achsenvorlagen verwenden, Freigabe/Reihenfolge aus der tatsächlichen Konfiguration und Grafiken aus empfangenen Zeichenbefehlen ableiten, ohne feste Freigabeliste oder Grafik-pro-Funktionscode-Tabelle. Alte Auswahl-Timeouts bei neuer Bestätigung ohne erneute Ausgabe löschen. Vollständige ICS-Zeichenblöcke, Modul-Familienauswahl und Markierungen offline prüfen.

- Bei Nicht-ICS-Dokumenten Sitzgrafiken aus Axis-Display-Bitmasken derselben Modul-Familie zeichnen und nur zugeordnete Achsen anbieten. Vorhandene Axis-Channels-/Axis-Enabled-Konfiguration derselben Modul-Familie berücksichtigen; das unbenutzte Axis Active nicht als Freigabe verwenden. Nicht zugeordnete Achsen in beiden Richtungen mit Umlauf überspringen und ihre Bewegung auch bei Ferneingaben sperren. Filter, Grafikmasken sowie leere und alte Konfigurationen offline prüfen.

- Beobachtetes CJSM2-EEPROM-Leseprotokoll, dekodierte Bereiche, BGM-Anmeldevergleich, Prüfung und abgelehnten ROM-Zugriff auf Deutsch und Englisch dokumentieren. Vollständige Falldokumentation und gerätespezifische Daten bleiben in privaten lokalen Analysedateien.

- Bei Android-GATT-Einrichtung Zeit für die menschliche Bluetooth-Passkey-Eingabe lassen, bei aktiver Steuerung die kurzen Überwachungszeiten erhalten. Qt-BlueZ-Peripheral-ConnectedState behandeln und Sitzungsrücksetzung durch doppelte Verbindungsmeldungen verhindern.

- BLE-Fehler des Linux-BGM getrennt vom CAN-Status anzeigen und Werbung nach dem Trennen eines Bluetooth-Geräts erneut versuchen. Bluetooth-4.0-Adapter ohne gleichzeitige Central-Mausverbindung und verbindbare Werbung diagnostizieren; geprüfte Galaxy-Tab-Suche ohne diese Mausverbindung dokumentieren.

- Optionalen authentifizierten Linux-BGM-BLE-Peripheral und ein **getrenntes natives Android-Studio-Projekt** (`android_bgm_remote/`, Kotlin/Gradle, ohne Qt/NDK) ergänzen. Übernahme/Rückgabe, Modus, Speed, Joystick und Sitzverstellung verwenden vorhandene BGM-Prüfungen. Lokale Rückgabe erhalten, Ferneingaben zeitlich begrenzen und passende Protokollvektoren/Offline-Tests ergänzen. Zweisprachige Android-Einrichtung, Gradle-Wrapper und Protokolldokumentation liefern. Den optionalen Qt-Fernsteuerungsclient auf Linux begrenzen.

- Leere Parameteransichten erklären, wenn geladene Werte durch Dongle-Stufe oder Such-/Gruppenfilter ausgeblendet sind. Alte Suche beim Öffnen/Lesen einer neuen Konfiguration auch in der Modulgruppenansicht leeren; Bearbeitungskontext erhalten. Offline-Regression für Berechtigung, Filter und erneutes Laden ergänzen.

- Bearbeitung aller zugeordneten beschreibbaren Ganzzahlfelder freigeben, mit Rohwerteingabe für benutzerdefinierte/Bitmasken-/Nullable-Editoren und ausdrücklichen Einträgen geprüfter Kind-3/4-Wertetabellen. Gewählte Berechtigungen, Schreibschutz, Rohwertgrenzen, Schritte, Textkodierung und Prüfsummen erhalten. Gesamtes Standarddokument und Oberflächenfreigaben offline sowie exakte Rückkehr nach Änderungen von Sonderfeldern/Bitmasken prüfen.

- Geprüfte Ganzzahl-Rohwertbearbeitung für numerischen Editor 13 unabhängig von Anzeige-Skalierung/-Präzision erlauben, darunter Speed Step Rate (2539). Rohwertgrenzen, Schrittweite, Berechtigung, Speicherbreite und Prüfsummen weiter prüfen; eingegebene Werte nicht in technische Einheiten umrechnen. Offline-Prüfungen für Dokument, Schreibplan und Oberfläche ergänzen.

- Konkurrierende Leseanmeldung nach dem Commit behandeln: Nach ausdrücklicher Ablehnung der anfänglichen Zugriffsanforderung `CF80/0x26` innerhalb der bisherigen Frist auf Freigabe warten und nur den noch nicht begonnenen Lesezugriff wiederholen. Fremden Zugriff erhalten, spätere/unbekannte Fehler weiterhin ablehnen und keinen Download oder Commit wiederholen. Regression mit simulierten Gegenstellen auf Knoten 2 und 3 prüfen.

- Das Schreibziel über vollständige frische Vergleiche der betroffenen Ausgangsdateien in den unterstützten Slots 2 und 3 ermitteln. Fehlende, veränderte, belegte oder mehrdeutige Ziele vor dem Download ablehnen; Schreibtransport, Rücklesen und Abschlussprüfung an den bestätigten Knoten binden. Damit nicht mehr Knoten 2 abfragen, wenn die Konfiguration von Knoten 3 stammt. Keine automatische Schreibwiederholung ergänzen.

- Nach BGM-Start/Wiederaufnahme eine aktuelle Controllerkonfiguration lesen und konfigurierte Modus-, Profil- und Sitzachsennamen anzeigen. Bedienung bis zum Abschluss samt bestätigter Zugriffsfreigabe sperren. Geprüfte Leseanfragen über den bestehenden Sender führen, zwischengespeicherte Namen ans private Profil binden und bei Power-down abbrechen. Offline-Prüfungen für Extraktion, Pipe-Transport, Abbruch, Zwischenspeicher und Oberfläche ergänzen.

- Sitzrückmeldungen für alle 16 Auswahlcodes annehmen; noch nicht zugeordnete Funktionen neutral nummerieren. Zurück/Weiter mit Umlauf durch bestätigte freigeschaltete Funktionen ergänzen, auch bei begrenzten Endpunkten, mit begrenzten X-Impulsen und Neutralpausen. Keine Endpunkte aus Timeouts ableiten; bei Konflikten, fehlenden Antworten, Fokusverlust oder Abbruch stoppen. Offline-Prüfungen für sparse/native/begrenzte Umläufe und die Oberfläche ergänzen.

- Im BGM-Sitzmodus den Joystick durch eine eigenständige QGraphicsView-Sitzgrafik und Zurück/Weiter/Hoch/Runter ersetzen. Die gemeldete Auswahl gelb markieren, vollständige aufgezeichnete Slot-4-Anzeigeblöcke auswerten und Neutralstellung bei Freigabe, Fokusverlust, Pause und Moduswechsel erhalten. Keine Positionsmessung oder automatische Übernahme ergänzen.

- Die BGM-Qt-Quick-Oberfläche durch Qt-Designer-`.ui`-Formulare und einen QGraphicsView-Joystick ersetzen. Offline-Wiedergabe und Tray auf Widgets umstellen, die drei Bedientasten sowie Neutralstellung/Eingabezeitüberwachung erhalten und QML-Tests durch Offline-Prüfungen für Maus/Touch, Fokus, Tray und Wiedergabe ersetzen. Qt-Quick-Buildabhängigkeiten entfernen.

- Bei der Suche nach Konfigurations-Repositories nicht antwortende Modul-Slots überspringen und im Manifest vermerken. Fristüberschreitungen während einer Sitzung/Übertragung sowie Schnittstellenfehler brechen weiterhin mit Aufräumen ab. Sparse- und vollständig stille Busse offline prüfen.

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
