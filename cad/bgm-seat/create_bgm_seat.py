#!/usr/bin/env python3
"""Run with FreeCAD / FreeCADCmd to build the editable BGM reference chair."""
import json
import math
import os
from pathlib import Path

import FreeCAD as App
import Part

OUTPUT = Path(os.environ.get('BGM_FREECAD_OUTPUT', str(Path(__file__).resolve().parent / 'output')))
YELLOW = (1.0, 0.96, 0.0)
SEAM = (0.53, 0.51, 0.03)
METAL = (0.47, 0.52, 0.55)
INSET = (0.88, 0.85, 0.03)


def expression(obj, name, value):
    obj.setExpression(name, value)


def build():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    doc = App.newDocument('BGM_Seat')
    doc.Label = 'BGM-Sitz – Bildvorlage, parametrisch'
    sheet = doc.addObject('Spreadsheet::Sheet', 'Parameters')
    sheet.Label = 'Parameter – Maße und Gelenke'
    sheet.set('A1', 'Parameter');sheet.set('B1', 'Wert');sheet.set('C1', 'Hinweis')
    rows = [
        ('UnitScale', '250 mm', 'Frei gewählte Skalierung; keine gemessenen Originalmaße'),
        ('SeatWidth', '=1.7*B2', 'Sitzbreite'),
        ('SeatDepth', '=1.35*B2', 'Sitztiefe'),
        ('SeatThickness', '=0.26*B2', 'Sitzpolsterdicke'),
        ('SeatHeight', '=1.65*B2', 'Höhe der Sitzpolstermitte'),
        ('BackWidth', '=1.5*B2', 'Rückenpolsterbreite'),
        ('BackHeight', '=1.7*B2', 'Rückenpolsterhöhe'),
        ('BackThickness', '=0.28*B2', 'Rückenpolsterdicke'),
        ('CushionGap', '=0.14*B2', 'Abstand zwischen Sitz und Rücken'),
        ('BackRecline', '8 deg', 'Rückenneigung nach hinten'),
        ('FootWidth', '=0.70*B2', 'Breite je Fußplatte'),
        ('FootDepth', '=0.72*B2', 'Tiefe je Fußplatte'),
        ('FootThickness', '=0.085*B2', 'Dicke je Fußplatte'),
        ('FootSpacing', '=0.86*B2', 'Seitlicher Abstand der Fußplattengelenke'),
        ('FootHeight', '=0.43*B2', 'Höhe der Fußplattengelenke'),
        ('TiltAngle', '0 deg', 'Sitzkantelung um die hintere Sitzkante'),
        ('LeftFootAngle', '0 deg', 'Linke Fußplatte hochklappen'),
        ('RightFootAngle', '0 deg', 'Rechte Fußplatte hochklappen'),
        ('BraceSpacing', '=0.56*B2', 'Seitlicher Abstand der Beinstützen-Streben'),
    ]
    for row, (alias, value, note) in enumerate(rows, 2):
        sheet.set(f'A{row}', alias);sheet.set(f'B{row}', value);sheet.setAlias(f'B{row}', alias);sheet.set(f'C{row}', note)
    sheet.setColumnWidth('A', 155);sheet.setColumnWidth('B', 120);sheet.setColumnWidth('C', 440)
    sheet.setStyle('A1:C1', 'bold', 'add')
    doc.recompute()
    root = doc.addObject('App::Part', 'Chair')
    root.Label = 'BGM-Sitz (keine Hersteller-Maßzeichnung)'
    root.addProperty('App::PropertyString', 'Reference', 'Vorlage')
    root.Reference = 'Bereitgestelltes BGM-Bild; Proportionen aus der vorhandenen BGM-3D-Geometrie'
    root.addProperty('App::PropertyString', 'Coordinates', 'Vorlage')
    root.Coordinates = 'X: links aus Sitzperspektive; -Y: vorwärts; Z: aufwärts; Maße in mm'
    tilt = doc.addObject('App::Part', 'SeatTilt')
    tilt.Label = 'Sitzgruppe – Gelenk an hinterer Sitzkante'
    root.addObject(tilt)
    tilt.Placement.Rotation = App.Rotation(App.Vector(1, 0, 0), 0)
    expression(tilt, 'Placement.Rotation.Angle', '-Parameters.TiltAngle')
    expression(tilt, 'Placement.Base.y', 'Parameters.SeatDepth / 2 * (1 - cos(Parameters.TiltAngle)) - Parameters.SeatHeight * sin(Parameters.TiltAngle)')
    expression(tilt, 'Placement.Base.z', 'Parameters.SeatHeight * (1 - cos(Parameters.TiltAngle)) + Parameters.SeatDepth / 2 * sin(Parameters.TiltAngle)')
    solids = []

    def box(name, label, parent, dimensions, position, color):
        body = doc.addObject('PartDesign::Body', name)
        body.Label = label
        parent.addObject(body)
        base = doc.addObject('PartDesign::AdditiveBox', name + 'Box')
        base.Label = 'Grundkörper – Länge/Breite/Höhe'
        body.addObject(base)
        for axis, value in zip(('Length', 'Width', 'Height'), dimensions):
            expression(base, axis, value)
        for axis, dimension in zip(('x', 'y', 'z'), ('Length', 'Width', 'Height')):
            expression(base, f'Placement.Base.{axis}', f'-{dimension} / 2')
        for axis, value in zip(('x', 'y', 'z'), position):
            expression(body, f'Placement.Base.{axis}', value)
        doc.recompute()
        fillet = body.newObject('PartDesign::Fillet', name + 'Round')
        fillet.Label = 'Abgerundete Kanten – Radius editierbar'
        fillet.Base = (base, ['Edge' + str(i + 1) for i in range(len(base.Shape.Edges))])
        expression(fillet, 'Radius', f'0.325 * min({base.Name}.Length, {base.Name}.Width, {base.Name}.Height)')
        doc.recompute()
        if fillet.Shape.isNull() or not fillet.Shape.isValid() or len(fillet.Shape.Solids) != 1:
            raise RuntimeError(f'Ungültiger gerundeter Körper: {name}: {fillet.State}')
        if App.GuiUp:
            base.ViewObject.Visibility = False
            fillet.ViewObject.ShapeColor = color
            body.ViewObject.ShapeColor = color
            fillet.ViewObject.LineColor = (0.18, 0.18, 0.13)
            fillet.ViewObject.DisplayMode = 'Flat Lines'
        solids.append(body)
        return body

    u = 'Parameters.UnitScale'
    zero = '0 mm'
    box('Seat', 'Sitzpolster – gelb', tilt,
        ['Parameters.SeatWidth', 'Parameters.SeatDepth', 'Parameters.SeatThickness'],
        [zero, zero, 'Parameters.SeatHeight'], YELLOW)
    for sign, suffix in [(-1, 'Right'), (1, 'Left')]:
        box('SeatSeam' + suffix, 'Sitznaht ' + suffix, tilt,
            [f'0.018 * {u}', f'1.1 * {u}', f'0.012 * {u}'],
            [f'{sign * 0.36} * {u}', f'-0.04 * {u}', 'Parameters.SeatHeight + Parameters.SeatThickness / 2 + 0.005 * Parameters.UnitScale'], SEAM)
    back = doc.addObject('App::Part', 'Backrest')
    back.Label = 'Rücken – mittig, mit Polsterspalt'
    tilt.addObject(back)
    back.Placement.Rotation = App.Rotation(App.Vector(1, 0, 0), -8)
    expression(back, 'Placement.Rotation.Angle', '-Parameters.BackRecline')
    expression(back, 'Placement.Base.y', 'Parameters.SeatDepth / 2 + (Parameters.BackHeight * sin(Parameters.BackRecline) + Parameters.BackThickness * cos(Parameters.BackRecline)) / 2')
    expression(back, 'Placement.Base.z', 'Parameters.SeatHeight + Parameters.SeatThickness / 2 + Parameters.CushionGap + (Parameters.BackHeight * cos(Parameters.BackRecline) + Parameters.BackThickness * sin(Parameters.BackRecline)) / 2')
    box('BackCushion', 'Rückenpolster – gelb', back,
        ['Parameters.BackWidth', 'Parameters.BackThickness', 'Parameters.BackHeight'], [zero] * 3, YELLOW)
    for sign, suffix in [(-1, 'Right'), (1, 'Left')]:
        box('BackSeam' + suffix, 'Rückennaht ' + suffix, back,
            [f'0.018 * {u}', f'0.014 * {u}', f'1.25 * {u}'],
            [f'{sign * 0.47} * {u}', '-Parameters.BackThickness / 2 - 0.005 * Parameters.UnitScale', f'0.05 * {u}'], SEAM)
    box('BackSeamCross', 'Rückennaht quer', back,
        [f'0.92 * {u}', f'0.014 * {u}', f'0.018 * {u}'],
        [zero, '-Parameters.BackThickness / 2 - 0.005 * Parameters.UnitScale', f'-0.05 * {u}'], SEAM)
    for sign, side in [(1, 'Left'), (-1, 'Right')]:
        label = 'Links' if sign == 1 else 'Rechts'
        box(side + 'Support', 'Beinstütze ' + label, tilt,
            [f'0.10 * {u}', f'0.10 * {u}', f'0.52 * {u}'],
            [f'{sign} * Parameters.BraceSpacing / 2', f'-0.7 * {u}', f'1.27 * {u}'], METAL)
        box(side + 'Extension', 'Teleskopabschnitt ' + label, tilt,
            [f'0.075 * {u}', f'0.075 * {u}', f'0.60 * {u}'],
            [f'{sign} * Parameters.BraceSpacing / 2', f'-0.7 * {u}', f'0.73 * {u}'], METAL)
        hinge = doc.addObject('App::Part', side + 'FootHinge')
        hinge.Label = 'Fußplattengelenk ' + label
        tilt.addObject(hinge)
        hinge.Placement.Rotation = App.Rotation(App.Vector(1, 0, 0), 0)
        expression(hinge, 'Placement.Base.x', f'{sign} * Parameters.FootSpacing / 2')
        expression(hinge, 'Placement.Base.y', f'-0.72 * {u}')
        expression(hinge, 'Placement.Base.z', 'Parameters.FootHeight')
        expression(hinge, 'Placement.Rotation.Angle', f'-Parameters.{side}FootAngle')
        box(side + 'Footplate', 'Fußplatte ' + label + ' – gelb', hinge,
            ['Parameters.FootWidth', 'Parameters.FootDepth', 'Parameters.FootThickness'],
            [zero, f'-0.34 * {u}', zero], YELLOW)
        box(side + 'FootInset', 'Trittfläche ' + label, hinge,
            [f'0.58 * {u}', f'0.58 * {u}', f'0.012 * {u}'],
            [zero, f'-0.34 * {u}', 'Parameters.FootThickness / 2 + 0.0065 * Parameters.UnitScale'], INSET)
    doc.recompute()
    report = {'reference': 'BGM illustration; dimensions illustrative, not measured',
        'units': 'mm', 'scale_mm_per_bgm_unit': sheet.UnitScale.Value,
        'bodies': [], 'freecad_version': App.Version()[:3]}
    for body in solids:
        report['bodies'].append({'name': body.Name, 'valid': body.Shape.isValid(),
            'solid_count': len(body.Shape.Solids), 'volume_mm3': body.Shape.Volume})
    if not all(b['valid'] and b['solid_count'] == 1 and b['volume_mm3'] > 0 for b in report['bodies']):
        raise RuntimeError('Modellprüfung fehlgeschlagen')
    # Use global placements so exported STEP preserves nested assembly poses.
    shapes = []
    for body in solids:
        shape = body.Shape.copy()
        shape.Placement = body.getGlobalPlacement()
        shapes.append(shape)
    Part.makeCompound(shapes).exportStep(str(OUTPUT / 'BGM-Sitz.step'))
    if App.GuiUp:
        import FreeCADGui as Gui
        view = Gui.activeDocument().activeView()
        yaw = math.radians(40)
        z = App.Vector(math.sin(yaw), -math.cos(yaw), (4.0 - 1.62) / 7.67)
        z.normalize();x = App.Vector(0, 0, 1).cross(z);x.normalize();y = z.cross(x)
        view.setCameraOrientation(App.Rotation(x, y, z, 'ZXY').Q)
        view.fitAll()
        Gui.activeDocument().getObject(sheet.Name).Visibility = False
        Gui.updateGui()
        view.saveImage(str(OUTPUT / 'BGM-Sitz.png'), 1000, 1000, 'White')
    doc.recompute()
    doc.saveAs(str(OUTPUT / 'BGM-Sitz.FCStd'))
    (OUTPUT / 'validation.json').write_text(json.dumps(report, indent=2) + '\n')
    print('BGM_FREECAD_OK', OUTPUT, 'bodies=', len(solids), flush=True)
    return doc


build()
