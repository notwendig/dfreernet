# Sitzansichten in BGM

[English](SEATING-3D.md) | [Deutsch](SEATING-3D.de.md)

Frische Offline-Aufnahmen des eingebetteten FreeCAD-Sitzes. Gelb markiert die ausgewählte Funktion; rote Pfeile zeigen die Bedienrichtung, keine gemessenen Positionen. Alle Pfeile haben runde Schäfte und flache Dreiecksspitzen mit gleichen Maßen. Die Dimensionen des Modells sind illustrativ.

| Neutral | Sitzhöhe |
|---|---|
| ![Neutral](screens/seat3d-neutral.png) | ![Lift](screens/seat3d-lift.png) |

| Rücken | Kanteln |
|---|---|
| ![Backrest](screens/seat3d-backrest.png) | ![Tilt](screens/seat3d-tilt.png) |

| Beinstützen | Beinlänge |
|---|---|
| ![Legrests](screens/seat3d-legrest.png) | ![Leg length](screens/seat3d-leg-length.png) |

| Linke Fußablage | Rechte Fußablage |
|---|---|
| ![Left footplate](screens/seat3d-left-footplate.png) | ![Right footplate](screens/seat3d-right-footplate.png) |

## Geometrie und Pfeile

- Rücken: links aus Sitzperspektive; Mittelpunkt auf der unteren Drehachse; Radius ½ Rückenlänge; 0° hinten, 90° oben, Bereich 0–110°.
- Kanteln/Fußablagen: 90°-Bögen mit Mittelpunkt an der Hinterkante und Anfang über der mittleren Vorderkante.
- Beinstützen: Strebenabstand 140 mm bei unverändertem Fußplattenabstand 215 mm. BGM zeigt einen mittigen Pfeil mit je einer Spitze an beiden Enden des kurzen Bogens zwischen −90° und 180°. Der Mittelpunkt liegt auf der oberen Drehachse, der Radius entspricht der halben sichtbaren Strebenlänge. Das FreeCAD-Modell unten verwendet denselben Bogen mit beiden Spitzen.
- Lift und Beinlänge: gerade Pfeile mittig über der Sitzfläche beziehungsweise zwischen den Streben.

![FreeCAD](screens/bgm-freecad-arrows.png)

[FreeCAD-Modell und Erzeugung](../cad/bgm-seat/README.de.md) · [PNG-zu-SVG-Werkzeug](../tools/png-to-svg/README.md)
