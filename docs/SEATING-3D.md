# BGM seating views

[English](SEATING-3D.md) | [Deutsch](SEATING-3D.de.md)

Fresh offline captures of the embedded FreeCAD chair. Yellow marks the selected function; red arrows indicate input direction, not measured actuator positions. All arrows have round shafts and flat triangular tips of matching dimensions. Model dimensions are illustrative.

| Neutral | Lift |
|---|---|
| ![Neutral](screens/seat3d-neutral.png) | ![Lift](screens/seat3d-lift.png) |

| Backrest | Tilt |
|---|---|
| ![Backrest](screens/seat3d-backrest.png) | ![Tilt](screens/seat3d-tilt.png) |

| Legrests | Leg length |
|---|---|
| ![Legrests](screens/seat3d-legrest.png) | ![Leg length](screens/seat3d-leg-length.png) |

| Left footplate | Right footplate |
|---|---|
| ![Left footplate](screens/seat3d-left-footplate.png) | ![Right footplate](screens/seat3d-right-footplate.png) |

## Geometry and arrows

- Backrest: on the seated person’s left; center on the lower hinge axis; radius half the backrest length; 0° backward, 90° upward, range 0–110°.
- Tilt/footplates: 90° arcs centered at the rear edge, starting above the middle of the front edge.
- Legrests: 140 mm brace spacing with unchanged 215 mm footplate spacing. BGM shows one centered arrow with a tip at each end of the short arc between −90° and 180°. Its center is on the upper hinge axis and its radius is half the visible brace length. The FreeCAD model below uses the same arc and both tips.
- Lift and leg length: straight arrows centered above the seat or between the braces.

![FreeCAD](screens/bgm-freecad-arrows.png)

[FreeCAD model and regeneration](../cad/bgm-seat/README.md) · [PNG-to-SVG tool](../tools/png-to-svg/README.md)
