# PNG → echte SVG-Pfade unter Fedora

Wiederverwendbares Kommandozeilenprogramm für einzelne PNGs und ganze Verzeichnisse. Es verwendet **VTracer 1.0**, erkennt Farbflächen/Konturen, glättet sie mit kubischen Bézierkurven und reduziert Punkte. Die Ausgabe enthält ausschließlich Vektorpfade, Gruppen und bei Teiltransparenz eine **Vektormaske** – keine `<image>`-Elemente, verlinkten PNGs oder Base64-Bilder. SVGs sind in Inkscape editierbar und ohne zusätzliche Rasterunschärfe skalierbar.

Die PNG-Dateien werden ausschließlich gelesen. Ohne `--overwrite` werden vorhandene SVGs übersprungen. Namenskollisionen werden vor Beginn abgelehnt; Dateien werden atomar geschrieben.

## Installation

Benötigt: Fedora Linux, Python ab 3.10 mit `venv`/pip. Für die optionale Renderprüfung wird Inkscape verwendet.

```bash
sudo dnf install python3 python3-pip inkscape
cd tools/png-to-svg
./install.sh
./png-to-svg --help
```

Das Installationsskript installiert `vtracer==1.0.0` und Pillow aus `requirements.txt` in die lokale `.venv`. System-Python und andere Projektumgebungen bleiben unverändert. Kein Rust-Compiler ist für die auf Fedora x86_64 getesteten Python-Wheels erforderlich. Ohne passendes Wheel kann pip einen Rust-Build benötigen (`sudo dnf install rust cargo gcc python3-devel`). Es werden keine heruntergeladenen Shell-Skripte ausgeführt.

Die Befehle funktionieren auch außerhalb dieses Ordners über den absoluten Programmpfad. Optional lässt sich mit `PNG_TO_SVG_PYTHON=/pfad/zur/venv/bin/python` eine andere vorbereitete Python-Umgebung verwenden.

## Einzelne Bilder

```bash
# bild.png -> bild.svg, im selben Verzeichnis
./png-to-svg '/pfad/bild.png'

# Separates Zielverzeichnis; ursprünglicher Dateiname bleibt erhalten
./png-to-svg '/pfad/bild.png' --output '/pfad/vektoren'

# Expliziter Name für eine einzelne Ausgabe
./png-to-svg '/pfad/bild.png' --output '/pfad/vektoren/bild.svg'

# Konturtreue mit Original-Farbauflösung, ohne feste Farbpalette
./png-to-svg bild.png --detail high --accuracy 8 --colors 0 --smoothing 0.15

# Kompakte mehrfarbige Icons, stärker bereinigt
./png-to-svg bild.png --colors 16 --smoothing 1.2 --speckle 5

# Schwarzweiß; Alpha bleibt erhalten, RGB wird absichtlich binarisiert
./png-to-svg symbol.png --mode mono --threshold 128
```

Einfarbige farbige Grafiken benötigen keinen Sondermodus: der normale Farbmodus erhält auch deren Farbe. `mono` ist eine ausdrückliche Schwarzweißumwandlung; opake weiße Flächen bleiben dabei weiß. VTracer verarbeitet beide Modi; Potrace ist nicht erforderlich.

## Verzeichnisse und Stapel

```bash
# Nur PNGs direkt im Ordner
./png-to-svg '/pfad/eingang' -o '/pfad/ausgang'

# Rekursiv, mit derselben Unterverzeichnisstruktur
./png-to-svg '/pfad/eingang' --recursive --output '/pfad/ausgang'

# Rekursiv neben den Originalen schreiben
./png-to-svg '/pfad/eingang' -r

# Mehrere PNGs in ein gemeinsames Ziel
./png-to-svg eins.png zwei.PNG -o svg

# Vorhandene SVGs ausdrücklich ersetzen (niemals PNGs)
./png-to-svg '/pfad/eingang' -r -o svg --overwrite
```

Dateiendungen werden ohne Beachtung der Groß-/Kleinschreibung erkannt. Leerzeichen in Pfaden sind unterstützt. Bei einer Kollision wie `a/bild.png` und `b/bild.png` im selben flachen Ausgabeordner bricht das Programm vor dem Schreiben ab. Ein rekursiver Lauf bewahrt die relativen Pfade. Symbolische Links werden nicht als SVG-Ausgabe überschrieben. Ein Batch verarbeitet weitere Bilder nach einem einzelnen Konvertierungsfehler und liefert am Ende einen Fehlerstatus.

## Parameter

| Parameter | Standard | Wirkung |
|---|---|---|
| `--detail low/balanced/high` | `balanced` | Vorgabe für Detailfilter, Glättung und Kurvenanpassung |
| `--accuracy 1..8` | `8` | Signifikante Bits je RGB-Kanal; 8 erhält die volle Eingangs-Farbauflösung |
| `--colors 0..256` | `0` | Maximale Palette der Farbpfade; 0 ohne feste Begrenzung. Kleinere Paletten verändern Farben absichtlich; die Alpha-Vektormaske behält ihre eigene Grauskala |
| `--smoothing 0..10` | Detail-Vorgabe | Toleranz der Bézier-Vereinfachung in Pixeln; höher = weniger Punkte/weniger Details |
| `--speckle 0..1000` | Detail-Vorgabe | Kleine Farbflächen unter diesem Flächenwert in px² entfernen; 0 deaktiviert den Filter |
| `--precision 0..8` | `3` | Nachkommastellen der SVG-Koordinaten |
| `--mode color/mono` | `color` | Farbige oder binarisierte Ausgabe |
| `--threshold 0..255` | `128` | Grauwertschwelle für `mono` |
| `--max-pixels` | `40000000` | Maximale Bildfläche als Speichergrenze pro Datei |
| `--overwrite` | aus | Nur vorhandene SVGs ausdrücklich ersetzen |
| `--validate datei.svg ...` | aus | Vorhandene SVGs prüfen, ohne zu konvertieren |

Die Detail-Vorgaben sind `low`: Flächenfilter 8 px² / Vereinfachung 2 px; `balanced`: 3 px² / 0,8 px; `high`: kein Flächenfilter / 0,15 px. Explizite `--speckle`-/`--smoothing`-Werte überschreiben die Vorgaben. Zusätzlich zum VTracer-Filter wird die Fläche der erzeugten Bézierpfade mathematisch bestimmt und zu kleine Farbpfade werden entfernt. Dünne Beschriftungen, Punkte und kleine Symbole können deshalb bei höheren Filterwerten verschwinden.

## Transparenz, Farben und Grenzen

- Breite, Höhe und `viewBox` übernehmen die PNG-Pixelmaße; das Seitenverhältnis bleibt erhalten.
- Vollständig transparente Pixel werden nicht in einen deckenden Hintergrund umgewandelt. RGB-Werte unsichtbarer Pixel sind keine sichtbaren Bildinhalte.
- Bei Teiltransparenz zeichnet eine zusätzliche Graustufen-Vektormaske den Alphakanal nach. Sie enthält ebenfalls nur Pfade. Die Deckkraft wird nicht auf Schwarz/Weiß reduziert; Original-Alpha wird ohne feste Alpha-Palettenbegrenzung nachgezeichnet. An geglätteten Kanten bleibt eine geometrische Annäherung möglich.
- Standardmäßig erfolgt keine feste Reduktion der Farbanzahl. Einfarbige Flächen behalten ihre RGB-Farbe. Clustering, Flächenmittelung, optionale Farbpaletten und Glättung können Übergangs-/Antialiasfarben ändern. Es findet keine automatische ICC-Farbprofilkonvertierung statt; für profilierte Bilder gegebenenfalls zuvor nach sRGB exportieren.
- SVG-Vektoren sind anschließend verlustfrei skalierbar. **Die Rekonstruktion aus Rasterdaten ist nicht mathematisch verlustfrei**: bereits verlorene Details werden nicht wiederhergestellt. Stärkere Glättung und weniger Farben verkleinern Dateien auf Kosten der Originaltreue.
- Fotos und Screenshots mit vielen Farben können sehr große SVGs erzeugen. Für Logos und UI-Symbole sind begrenzte Farbpaletten oft sinnvoll.
- Beschriftungen werden als Konturen nachgezeichnet, nicht per OCR in Text umgewandelt. Inkscape kann die Pfade bearbeiten, aber keine ursprünglichen Schriften/3D-Objekte zurückgewinnen.
- Eine vollständig transparente PNG ergibt eine leere, gültige SVG-Zeichenfläche. Animierte PNGs werden abgelehnt, statt unbemerkt nur einen Frame zu übernehmen.

## Validieren und in Inkscape bearbeiten

```bash
./png-to-svg --validate bild.svg weitere.svg

# Unabhängige Syntax-/Renderprüfung mit Inkscape
inkscape bild.svg --export-type=png --export-filename=/tmp/bild-pruefung.png
inkscape bild.svg
```

Der eingebaute Validator prüft XML, Namespace, endliche `viewBox`-/Pfadkoordinaten, erlaubte Vektorelemente und Attribute. Rasterelemente, aktive Inhalte, externe Ressourcen, DTDs und eingebettete Daten werden abgelehnt. Er ist eine strukturelle Prüfung des erzeugten Formats, kein vollständiger allgemeiner SVG-Schema-Validator. Die unabhängige Inkscape-Renderprüfung deckt die tatsächliche Darstellbarkeit ab.

In Inkscape lassen sich Farbpfade direkt mit dem Knotenwerkzeug bearbeiten. Für teiltransparente Grafiken liegt die Farbgruppe unter einer editierbaren Vektormaske (Objekt → Maske); die Pfade der Maske befinden sich in `<defs>`. Einfache Grafiken ohne Zwischen-Alpha benötigen keine Maske.

Rückgabewerte: `0` erfolgreich (einschließlich übersprungener bestehender SVGs), `1` mindestens ein Datei-/Validierungsfehler, `2` falsche Argumente, fehlende Abhängigkeiten oder Ausgabekollisionen.

## Automatische Tests

```bash
.venv/bin/python test_png_to_svg.py
```

Die Tests erzeugen temporäre Rastervorlagen und prüfen echte Bézierpfade, flächige Originalfarben, Seitenverhältnis, Teiltransparenz und Löcher im unabhängigen Inkscape-Renderer, Farbanzahl, Schwarzweiß, Artefaktfilter, winzige/leere Bilder, rekursive Verarbeitung, Namenskollisionen, Nichtüberschreiben, unveränderte PNG-Prüfsummen und das Ablehnen eingebetteter Rasterdaten. Ohne Inkscape wird ausschließlich der entsprechende Render-Test übersprungen.

Zusätzlich wurden auf Fedora mit Python 3.14 das bereitgestellte RGBA-Beispiel sowie vorhandene Fahr-/Sitz-PNGs aus `docs/screens` konvertiert. Ergebnisse liegen lokal unter `build/png-to-svg-results/` beziehungsweise im mitgelieferten Archiv unter `examples/`; diese Konvertierung verändert oder startet keine BGM-/CAN-Komponente.

## Dateien und Quellen

- `png-to-svg`: unmittelbar ausführbarer Starter.
- `png_to_svg.py`: vollständiges CLI, Konvertierung und Validierung.
- `install.sh`, `requirements.txt`: lokale Abhängigkeiten.
- `test_png_to_svg.py`: eigenständige Offline-Integrationstests.

VTracer-API und Parameter: [offizielle Python-Dokumentation](https://github.com/visioncortex/vtracer/blob/master/crates/vtracer-py/README.md). Die getestete Version ist bewusst in `requirements.txt` festgelegt.
