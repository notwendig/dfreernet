# BGM-Sitz als bearbeitbares FreeCAD-Modell

[English](README.md) | [Deutsch](README.de.md)

![Aktuelles FreeCAD-Modell](../../docs/screens/bgm-freecad-arrows.png)

Die Bildvorlage wird als räumliches Sitzmodell mit gelben, abgerundeten Polstern und zwei separaten Fußplatten nachgebildet. Es ist eine proportionale Rekonstruktion aus der BGM-Grafik und der vorhandenen BGM-3D-Geometrie. Tiefen und Skalierung sind abgeleitet, keine gemessenen Herstellermaße. Die Basisdatei enthält keine Batterieanzeige, Pfeile, M2-Beschriftung oder Bildschirmrahmen; die gesonderte Pfeilvariante ergänzt nur die Bewegungspfeile.

## Öffnen

`output/BGM-Sitz.FCStd` in FreeCAD öffnen. Es werden keine Zusatz-Workbenches und keine Python-Proxies benötigt. Die Datei enthält native FreeCAD-Objekte und lässt sich ohne die Erzeugungsskripte bearbeiten. Auf diesem Rechner ist FreeCAD 1.1.4 als Flatpak installiert:

```bash
flatpak run org.freecad.FreeCAD "$PWD/cad/bgm-seat/output/BGM-Sitz.FCStd"
```

Weitere Dateien:

- `output/BGM-Sitz.step`: austauschbare BREP-Volumenkörper für andere CAD-Systeme; ohne den FreeCAD-Parameterbaum.
- `output/BGM-Sitz.png`: Vorschau.
- `output/validation.json`: Gültigkeit und Volumen der 15 Einzelkörper.
- `output/editability-check.json`: Prüfung von Skalierung, Gelenken und erneutem STEP-Import.

## Bearbeiten

Die Tabelle **Parameter – Maße und Gelenke** steuert die Abmessungen. Die frei gewählte Skalierung `UnitScale = 250 mm` ergibt eine Sitzbreite von 425 mm. Die abgeleiteten Tabellenzellen enthalten Formeln; sie lassen sich bei Bedarf durch eigene Maße ersetzen. Ändern der Skalierung aktualisiert alle proportional davon abhängigen Teile.

Wichtige Parameter sind Sitzbreite/-tiefe/-dicke, Sitzhöhe, Rückenmaße, Polsterspalt, Rückenneigung sowie Breite, Tiefe, Dicke und Abstand der Fußplatten. `TiltAngle` kantelt die Sitzgruppe um die hintere Sitzkante. `LeftFootAngle` und `RightFootAngle` klappen die Fußplatten unabhängig hoch.

Im Modellbaum befinden sich **15 separate PartDesign-Körper**:

- Sitzpolster und zwei Nahtstreifen;
- Rückenpolster mit zwei Längsnähten und einer Quernaht;
- links/rechts je Beinstütze, Teleskopabschnitt, Fußplatte und Trittfläche.

Jeder Körper besteht aus einem editierbaren additiven Grundquader und einer nativen Kantenverrundung. Maße, Radius, Position, Farbe und Sichtbarkeit sind separat zugänglich. Die Nähte sind schmale, separat bearbeitbare Körper auf dem Polster; keine Rastertexturen. Formeln können im Eigenschafteneditor gelöst werden, wenn ein Teil unabhängig von der gemeinsamen Tabelle modelliert werden soll. Globale Standardachsen: X seitlich nach links aus Sitzperspektive, −Y vorwärts, Z aufwärts; Maße in Millimetern.

## Neu erzeugen und prüfen

In FreeCAD **Makro → Makros → Create-BGM-Seat.FCMacro → Ausführen** wählen. Das Makro erzeugt die Datei, den STEP-Export und die Farbansicht erneut. Bestehende Ausgaben werden dabei ersetzt; FreeCAD kann eigene Sicherungskopien anlegen. Es werden keine Quelldateien oder BGM-/CAN-Zustände verändert.

Nur Geometrie im Kommandozeilenmodus erzeugen:

```bash
flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/create_bgm_seat.py"
flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/validate_bgm_seat.py"
```

Diese Befehle von der Projektwurzel aus ausführen. `BGM_FREECAD_OUTPUT` kann beim Erzeugen ein alternatives Zielverzeichnis vorgeben. Für Farben, Sichtbarkeiten und die Vorschau das GUI-Makro verwenden. `Render-BGM-Seat.FCMacro` richtet eine bestehende Datei für die Vorschau aus, ohne die Geometrie neu zu erzeugen.

Die Prüfung öffnet die FCStd erneut, kontrolliert 15 gültige Volumenkörper, ändert die Skalierung und prüft das kubische Volumenverhältnis. Sie verstellt die Kantelung und ein Fußplattengelenk und prüft die tatsächliche Drehrichtung. Danach wird der STEP-Export erneut als 15 gültige Volumenkörper eingelesen. Die temporären Prüfänderungen werden nicht gespeichert.

## Verwendung in der BGM-3D-Ansicht

Das BGM verwendet dieses Modell direkt als Quelle für seine 3D-Sitzgeometrie. Nach Änderungen an `output/BGM-Sitz.FCStd` den Export neu erzeugen:

```bash
flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/export_bgm_mesh.py"
cmake --build build/RELEASE --target qt_attendant -j2
```

Der Export liest die 15 nativen Fillet-Körper, Positionen und Gelenkgruppen. Er schreibt `qt_attendant/assets/bgm-seat.json` mit 0,3 mm linearer und 0,35 rad Winkel-Netztoleranz. Flächennormalen werden aus den CAD-Flächen berechnet. Der eingebettete Export enthält den SHA256 der Quelle; der 3D-Test gleicht ihn mit der FCStd-Datei ab und prüft Körperzahl, Dreiecke und Normalen. Bei der Erzeugung werden weder die FCStd-Quelle noch CAN-Daten geändert.

Die CAD-Achsen werden in die Qt-Szenenachsen umgerechnet und die frei gewählte CAD-Skalierung normalisiert. Das BGM hebt weiterhin ausschließlich die bestätigten Sitzfunktionen gelb hervor; die übrigen Teile erscheinen grau. Die Bewegungspfeile bleiben zusätzliche Anzeigeobjekte. FreeCAD ist keine Laufzeitabhängigkeit der App.

## Alle Bewegungspfeile als rote Volumenkörper

`output/BGM-Sitz-mit-Pfeilen.FCStd` ergänzt das Sitzmodell um **13 rote, separat bearbeitbare Pfeilkörper**, aufgeteilt in sieben ein-/ausblendbare Funktionsgruppen:

- Fußplatten links/rechts: jeweils mittige 90°-Klapppfeile von der Vorderkante nach hinten, Kreismittelpunkt an der Hinterkante;
- Beinstützen gemeinsam: genau ein Bogenpfeil von −90° bis 180° um die obere Drehachse;
- Beinlänge: hoch/runter;
- Sitzhöhe: hoch/runter;
- Rücken: vor/zurück;
- Kanteln: großer 90°-Bogen, mittig über der Sitzfläche mit Kreismittelpunkt an der hinteren Sitzkante.

Die geraden Pfeile sind native PartDesign-Körper mit additivem Zylinder und einer überlappenden Kegelspitze. Die gebogenen Kantel- und Fußablagenpfeile bestehen aus einem editierbaren Torussegment und einer Kegelspitze, die zu jeweils einem gültigen Volumenkörper vereinigt sind. Jeder Richtungspfeil hat genau eine Spitze. Im Modellbaum lassen sich Maße, Radien, Lage und Sichtbarkeit ändern; mit allen Pfeilen enthält die Variante 28 Volumenkörper.

`Add-Movement-Arrows.FCMacro` erzeugt diese Variante in der FreeCAD-GUI mit roten Farben und Vorschau. `add_movement_arrows.py` erzeugt die Geometrie im Kommandozeilenmodus; `validate_movement_arrows.py` prüft die gespeicherte Datei, echte Änderungen an geraden/gebogenen Pfeilen und den STEP-Rückimport. Die Variante hat einen eigenen STEP-Export und eine eigene PNG-Vorschau. Die Basisdatei `BGM-Sitz.FCStd` und der daraus eingebettete Sitz in der BGM-Anwendung bleiben erhalten.

Lift und Beinlänge behalten ihre mittigen geraden Pfeile. Die Kantel- und Fußablagenpfeile beschreiben jeweils einen großen 90°-Viertelkreis über der Fläche: Mittelpunkt an der Hinterkante, Radius gleich Flächentiefe, Anfang über der mittleren Vorderkante und Ende nach oben/hinten. Zwei Gegenrichtungsspitzen und eine kleine Lücke zeigen Klappen und Zurückklappen. `ArcSpanDegrees = 90°` und `ArcCentre` sind in den FreeCAD-Pfeilkörpern dokumentiert.

Alle Pfeile sind rot und verwenden denselben Schaftradius und Spitzenradius wie die Lift-Pfeile. Die Rückenpfeile liegen links aus Sicht des Sitzenden, in einer Ebene seitlich außerhalb des Polsters. Ihr Kreismittelpunkt liegt auf der verlängerten unteren Rücken-Drehachse. Der Radius beträgt die halbe Rückenlänge. Die Winkel gelten von 0° nach hinten über 90° nach oben bis 110°.

Die Streben stehen mit `BraceSpacing = 140 mm` enger zusammen; die Fußplatten behalten `FootSpacing = 215 mm`. Der gemeinsame Beinstützenpfeil hat genau eine Spitze und den Bogen von −90° nach 180° im Uhrzeigersinn (bei 0° hinten und 90° oben: 90° Drehweg). Sein Mittelpunkt liegt mittig zwischen den Streben auf der oberen Beinstützenachse, sein Radius ist die halbe sichtbare Gesamtlänge der teleskopischen Strebe (137,5 mm bei Standardskalierung). Die Winkel folgen weiterhin 0° nach hinten und 90° nach oben.
