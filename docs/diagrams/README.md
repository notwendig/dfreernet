# PlantUML diagrams / PlantUML-Diagramme

[Development (EN)](../DEVELOPMENT.md) · [Entwicklung (DE)](../DEVELOPMENT.de.md)

Source-based overview of the dfreernet 2.0.2 working tree. The diagrams summarize the implemented components and interactions. The control lifecycle is a conceptual view of several combined state machines. The interpretation of the speed-restriction messages remains provisional.

Quelltextbasierte Übersicht des dfreernet-Arbeitsstands 2.0.2. Die Diagramme fassen die implementierten Komponenten und Abläufe zusammen. Der Steuerungszustand ist eine vereinfachte Darstellung mehrerer Zustandsautomaten. Die Deutung der CAN-Meldungen zur Geschwindigkeitsbegrenzung ist weiterhin vorläufig.

| Diagram / Diagramm | PlantUML | SVG |
| --- | --- | --- |
| System architecture / Systemarchitektur | [Source](01-system-architecture.puml) | [SVG](01-system-architecture.svg) |
| Document and parameter editor / Dokument- und Parametereditor | [Source](02-document-model.puml) | [SVG](02-document-model.svg) |
| Repository write / Steuergeräteprogrammierung | [Source](03-controller-write.puml) | [SVG](03-controller-write.svg) |
| BGM runtime / BGM-Klassen | [Source](04-bgm-classes.puml) | [SVG](04-bgm-classes.svg) |
| BGM startup / BGM-Start | [Source](05-bgm-startup.puml) | [SVG](05-bgm-startup.svg) |
| Control lifecycle / Steuerungszustände | [Source](06-bgm-control-state.puml) | [SVG](06-bgm-control-state.svg) |
| CAN feedback and rendering / CAN-Rückmeldungen und Darstellung | [Source](07-bgm-display.puml) | [SVG](07-bgm-display.svg) |
| BLE remote / BLE-Fernsteuerung | [Source](08-ble-remote.puml) | [SVG](08-ble-remote.svg) |

## Generate / Erzeugen

Fedora dependencies / Fedora-Abhängigkeiten

```bash
sudo dnf install plantuml graphviz
```

From the project root / Im Projektverzeichnis

```bash
env JAVA_TOOL_OPTIONS=-Djava.awt.headless=true plantuml -failfast2 -tsvg docs/diagrams/*.puml
```

SVGs can be opened in a browser or Inkscape. Edit the corresponding `.puml` file and regenerate the SVG. Java headless mode allows generation without an active desktop.

SVG-Dateien lassen sich im Browser oder in Inkscape öffnen. Änderungen erfolgen in der jeweiligen `.puml`-Datei und werden danach neu gerendert. Der Java-Headless-Modus ermöglicht das Erzeugen ohne aktive Desktop-Sitzung.
