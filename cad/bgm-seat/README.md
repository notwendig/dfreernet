# Editable BGM chair in FreeCAD

[English](README.md) | [Deutsch](README.de.md)

The BGM illustration is reconstructed as **15 native, editable chair solids**. Dimensions and depth are illustrative; this is not a measured manufacturer model. The application embeds a tessellated export of these bodies. FreeCAD is needed only for editing/regeneration, not at runtime.

![Current FreeCAD chair with red motion arrows](../../docs/screens/bgm-freecad-arrows.png)

## Files

| File | Contents |
|---|---|
| `output/BGM-Sitz.FCStd` | Parametric chair, with a spreadsheet, native additive boxes and fillets |
| `output/BGM-Sitz.step` | The 15 chair BREP solids for other CAD systems |
| `output/BGM-Sitz-mit-Pfeilen.FCStd` | Chair plus 13 separately editable red arrow solids; 28 solids total |
| `output/BGM-Sitz-mit-Pfeilen.step` | Matching assembly geometry |
| `create_bgm_seat.py`, `Create-BGM-Seat.FCMacro` | Generate the chair and its native parameters |
| `add_movement_arrows.py`, `Add-Movement-Arrows.FCMacro` | Generate the arrow variant and save GUI colors/preview |
| `export_bgm_mesh.py` | Export the 15 chair bodies into the embedded Qt resource |
| `validate_bgm_seat.py`, `validate_movement_arrows.py` | Reopen and verify shapes, parameter edits and STEP round trips |

Open an FCStd file directly in FreeCAD. No extra workbench or custom Python proxy is needed to edit the saved native objects. The tested host uses FreeCAD 1.1.4 as a Flatpak:

```sh
flatpak run org.freecad.FreeCAD "$PWD/cad/bgm-seat/output/BGM-Sitz-mit-Pfeilen.FCStd"
```

## Parameters and motion symbols

The spreadsheet starts with `UnitScale = 250 mm` per BGM scene unit, giving a 425 mm seat width. Width, depth, thickness, cushion gap and hinge angles can be edited. The chair coordinate system is X toward the seated person's left, −Y forward and Z upward. Changing scale updates dependent dimensions. Fillet radii, component placements and visibility remain editable in the native feature tree.

All motion arrows are red and use the same round shaft thickness and flat triangular tips as the BGM view. Straight shafts are cylinders and curved shafts are torus segments. Each tip is an editable wedge. The joined solids are organized in groups that can be hidden individually.

| Function | Final geometry |
|---|---|
| Lift | Straight up/down pair centered above the seat |
| Leg length | Straight pair centered between the braces |
| Tilt | Large 90° arc above the seat; center at its rear edge, radius equal to seat depth |
| Each footplate | Centered 90° folding arc from its front edge toward the rear; center at the rear edge |
| Backrest | On the seated person's left; center on the extended lower backrest axis; radius half the backrest length; 0° backward, 90° upward, range 0–110° |
| Legrests | One centered short arc with a tip at each end, from −90° to 180°, radius half the visible telescoping-brace length |

With the angle convention 0° backward and 90° upward, the clockwise legrest path from −90° to 180° has a signed sweep of −90°. `StartDegrees`, `EndDegrees`, `SweepDegrees`, `ArcCentre`, `SingleDirection` and `RotationDirection` record the construction in the native arrow object. `BraceSpacing = 140 mm` brings the braces closer together; `FootSpacing = 215 mm` retains the footplate spacing. These are illustrative defaults.

## Regenerate and validate

From the repository root, run the macros in the FreeCAD GUI to preserve colors and previews. Generation replaces its output files; FreeCAD may retain backups. Source code and CAN state are not modified.

```sh
flatpak run org.freecad.FreeCAD "$PWD/cad/bgm-seat/Create-BGM-Seat.FCMacro"
flatpak run org.freecad.FreeCAD "$PWD/cad/bgm-seat/Add-Movement-Arrows.FCMacro"

flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/validate_bgm_seat.py"
flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/validate_movement_arrows.py"
```

The Python generators also work with `FreeCADCmd` for geometry-only output. `BGM_FREECAD_OUTPUT` selects an alternate base-chair output directory. GUI macros save display properties. `Render-BGM-Seat.FCMacro` restores the base-chair camera without regenerating shapes.

The validators check valid solids and positive volume, proportional scaling, actual hinge direction, native feature edits, arrow centers/radii/directions and STEP reimport. Temporary test edits are not saved. Results are written to the JSON reports in `output/`.

## Export into the BGM application

After saving edits to the base chair, regenerate its embedded surface meshes and rebuild:

```sh
flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/export_bgm_mesh.py"
cmake --build build/RELEASE --target qt_attendant -j2
```

The exporter writes `qt_attendant/assets/bgm-seat.json` with 0.3 mm linear and 0.35 rad angular tessellation tolerances. It derives normals from CAD surfaces, converts coordinates and normalizes scale. The embedded resource records the FCStd SHA256; the model test checks this source match, finite geometry, normals, parallel footplates and selection highlights.

In the BGM, confirmed seat functions determine yellow/gray chair highlights. Red motion symbols are separate display objects and do not represent measured actuator positions. The arrow variant does not replace the base geometry source.
