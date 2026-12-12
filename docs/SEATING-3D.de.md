# Sitzansichten in 2.0.0

[English](SEATING-3D.md) | [Deutsch](SEATING-3D.de.md)

Frische Offline-Aufnahmen des eingebetteten FreeCAD-Sitzes. Gelb markiert die ausgewählte Funktion; rote Pfeile zeigen die Bedienrichtung, keine gemessenen Positionen. Alle Schäfte und Spitzen haben Lift-Stärke. Die Dimensionen des Modells sind illustrativ.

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
- Beinstützen: Strebenabstand 140 mm bei unverändertem Fußplattenabstand 215 mm. Genau ein mittiger Pfeil im Uhrzeigersinn von −90° nach 180°; Mittelpunkt auf der oberen Drehachse, Radius ½ sichtbare Strebenlänge. Bei 0° hinten / 90° oben entspricht dies −90° Drehweg.
- Lift und Beinlänge: gerade Pfeile mittig über der Sitzfläche beziehungsweise zwischen den Streben.

![FreeCAD](screens/bgm-freecad-arrows.png)

[FreeCAD-Modell und Erzeugung](../cad/bgm-seat/README.de.md) · [PNG-zu-SVG-Werkzeug](../tools/png-to-svg/README.md)
