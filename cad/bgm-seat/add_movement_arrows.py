"""Add every BGM motion arrow as a separate editable red solid.

The original BGM-Sitz.FCStd remains the source of the runtime chair meshes.
This produces BGM-Sitz-mit-Pfeilen.FCStd and a separate STEP assembly.
"""
from pathlib import Path
import json
import math
import FreeCAD as App
import Part

FOLDER = Path(__file__).resolve().parent / 'output'
RED = (0.9, 0.03, 0.03)


def cad(value, scale):
    x, y, z = value
    return App.Vector(x * scale, -z * scale, y * scale)


def add_arrows():
    doc = App.openDocument(str(FOLDER / 'BGM-Sitz.FCStd'))
    doc.Label = 'BGM-Sitz – alle Bewegungspfeile rot'
    scale = doc.Parameters.UnitScale.Value
    root = doc.addObject('App::Part', 'MovementArrows')
    root.Label = 'Bewegungspfeile – rot (einzeln ein-/ausblendbar)'
    roots = []
    u = 'Parameters.UnitScale'
    lift_shaft = .7 * 1.18 * .055
    lift_head_length = .7 * 1.18 * .30
    lift_head_radius = .7 * 1.18 * .15

    def red(obj):
        if App.GuiUp:
            obj.ViewObject.ShapeColor = RED
            obj.ViewObject.LineColor = (0.35, 0.01, 0.01)
            obj.ViewObject.DisplayMode = 'Flat Lines'

    def pair(name, label, position, direction, size):
        group = doc.addObject('App::Part', name)
        group.Label = label
        root.addObject(group)
        size *= 1.18
        origin, axis = cad(position, scale), cad(direction, 1)
        for sign, suffix in [(1, 'Positive'), (-1, 'Negative')]:
            body = doc.addObject('PartDesign::Body', name + suffix)
            body.Label = label + (' + ' if sign > 0 else ' − ') + '(rot)'
            group.addObject(body)
            body.addProperty('App::PropertyString', 'Motion', 'BGM')
            body.Motion = label
            body.Placement = App.Placement(origin + sign * .14 * size * scale * axis,
                                            App.Rotation(App.Vector(0, 0, 1), sign * axis))
            # Keep shaft and head overlapping as in the actual 3D view.
            shaft = body.newObject('PartDesign::AdditiveCylinder', name + suffix + 'Shaft')
            shaft.Label = 'Pfeilschaft – Radius und Länge'
            shaft.setExpression('Radius', f'{lift_shaft} * {u}')
            shaft.setExpression('Height', f'{size * .22} * {u}')
            doc.recompute()
            head = body.newObject('PartDesign::AdditiveCone', name + suffix + 'Head')
            head.Label = 'Eine Pfeilspitze – Radius und Länge'
            head.setExpression('Radius1', f'{lift_head_radius} * {u}')
            head.Radius2 = 0
            head.setExpression('Height', f'{lift_head_length} * {u}')
            head.setExpression('Placement.Base.z', f'{size * .16} * {u}')
            doc.recompute()
            red(body);red(head)
            if App.GuiUp:
                shaft.ViewObject.Visibility = False
            roots.append(body)

    def curved_pair(prefix, group_name, label, position, radius_units, middle_degrees,
                    half_span_degrees, zero_back=False, single=False, clockwise=False):
        tip_units, shaft_units = lift_head_length, lift_shaft
        group = doc.addObject('App::Part', group_name)
        group.Label = label
        root.addObject(group)
        radius = radius_units * scale
        centre = cad(position, scale)
        y_sign = 1 if zero_back else -1
        frame = App.Rotation(App.Vector(0, y_sign, 0), App.Vector(0, 0, 1),
                             App.Vector(y_sign, 0, 0), 'ZXY')
        middle = math.radians(middle_degrees)
        sweep_degrees = 2 * half_span_degrees - 360 if single and clockwise else 2 * half_span_degrees
        for sign, suffix in ([(1, 'Positive')] if single else [(1, 'Positive'), (-1, 'Negative')]):
            start = middle - math.radians(half_span_degrees) if single else middle + sign * math.radians(7)
            end = start + math.radians(sweep_degrees) if single else middle + sign * math.radians(half_span_degrees)
            travel_sign = -1 if single and clockwise else sign
            shaft_end = end - travel_sign * tip_units / radius_units
            lo, hi = sorted((start, shaft_end))
            shaft = doc.addObject('Part::Torus', prefix + suffix + 'Shaft')
            shaft.Label = 'Gebogener Pfeilschaft – Radien und Winkel'
            group.addObject(shaft)
            shaft.setExpression('Radius1', f'{radius_units} * {u}')
            shaft.setExpression('Radius2', f'{shaft_units} * {u}')
            shaft.Angle3 = math.degrees(hi - lo)
            shaft.Placement = App.Placement(centre, frame.multiply(
                App.Rotation(App.Vector(0, 0, 1), math.degrees(lo))))
            head = doc.addObject('Part::Cone', prefix + suffix + 'Head')
            head.Label = 'Eine Pfeilspitze in Klapprichtung'
            group.addObject(head)
            head.setExpression('Radius1', f'{lift_head_radius} * {u}')
            head.Radius2 = 0
            head.setExpression('Height', f'{tip_units + shaft_units} * {u}')
            tangent = travel_sign * App.Vector(0, -y_sign * math.sin(end), math.cos(end))
            end_point = centre + App.Vector(0, y_sign * radius * math.cos(end), radius * math.sin(end))
            base = end_point - tangent * ((tip_units + shaft_units) * scale)
            head.Placement = App.Placement(base, App.Rotation(App.Vector(0, 0, 1), tangent))
            fused = doc.addObject('Part::Fuse', prefix + 'Arrow' + suffix)
            fused.Label = label + (' ' if single else ' + ' if sign > 0 else ' − ') + '(rot)'
            group.addObject(fused)
            fused.Base = shaft;fused.Tool = head
            fused.addProperty('App::PropertyVector', 'ArcCentre', 'BGM')
            fused.ArcCentre = centre
            fused.addProperty('App::PropertyAngle', 'ArcSpanDegrees', 'BGM')
            fused.ArcSpanDegrees = abs(sweep_degrees)
            fused.addProperty('App::PropertyAngle', 'SweepDegrees', 'BGM');fused.SweepDegrees = sweep_degrees
            fused.addProperty('App::PropertyAngle', 'StartDegrees', 'BGM');fused.StartDegrees = middle_degrees - half_span_degrees
            fused.addProperty('App::PropertyAngle', 'EndDegrees', 'BGM');fused.EndDegrees = middle_degrees + half_span_degrees
            fused.addProperty('App::PropertyBool', 'SingleDirection', 'BGM');fused.SingleDirection = single
            fused.addProperty('App::PropertyString', 'RotationDirection', 'BGM');fused.RotationDirection = 'counterclockwise' if travel_sign > 0 else 'clockwise'
            fused.addProperty('App::PropertyVector', 'AngleZeroDirection', 'BGM')
            fused.AngleZeroDirection = App.Vector(0, y_sign, 0)
            fused.addProperty('App::PropertyVector', 'AngleNinetyDirection', 'BGM')
            fused.AngleNinetyDirection = App.Vector(0, 0, 1)
            fused.addProperty('App::PropertyVector', 'TipDirection', 'BGM')
            fused.TipDirection = tangent
            doc.recompute()
            red(fused)
            if App.GuiUp:
                shaft.ViewObject.Visibility = False;head.ViewObject.Visibility = False
            roots.append(fused)

    for side, x in [('Left', .43), ('Right', -.43)]:
        label = 'links' if side == 'Left' else 'rechts'
        plate = doc.getObject(side + 'Footplate').getGlobalPlacement().Base
        foot_rear = -plate.y / scale - doc.Parameters.FootDepth.Value / scale / 2
        foot_radius = doc.Parameters.FootDepth.Value / scale
        curved_pair(side + 'Foot', side + 'FootArrows', 'Fußplatte ' + label + ' – 90° nach hinten, Mittelpunkt Hinterkante',
                    (plate.x / scale, (plate.z + doc.Parameters.FootThickness.Value / 2) / scale + .08,
                     foot_rear), foot_radius, 45, 45)
    support = doc.LeftSupport.getGlobalPlacement().Base
    extension = doc.LeftExtension.getGlobalPlacement().Base
    upper = support.z + doc.LeftSupportBox.Height.Value / 2
    lower = extension.z - doc.LeftExtensionBox.Height.Value / 2
    curved_pair('Legrest', 'LegrestArrows', 'Beinstützen – mittig, im Uhrzeigersinn −90° bis 180°',
                ((doc.LeftSupport.getGlobalPlacement().Base.x + doc.RightSupport.getGlobalPlacement().Base.x) / scale / 2, upper / scale, -support.y / scale),
                (upper - lower) / scale / 2, 45, 135, zero_back=True, single=True, clockwise=True)
    pair('LegLengthArrows', 'Beinlänge – hoch/runter', (0, .9, .85), (0, 1, 0), .6)
    seat_top = (doc.Parameters.SeatHeight.Value + doc.Parameters.SeatThickness.Value / 2) / scale
    pair('LiftArrows', 'Sitzhöhe – hoch/runter', (0, seat_top + .6, 0), (0, 1, 0), .7)
    back_axis = doc.BackCushion.getGlobalPlacement().multVec(App.Vector(0, 0, -doc.Parameters.BackHeight.Value / 2))
    curved_pair('Recline', 'ReclineArrows', 'Rücken links (Sitzperspektive), 0° hinten / 90° oben',
                ((back_axis.x + doc.Parameters.BackWidth.Value / 2) / scale + .25, back_axis.z / scale, -back_axis.y / scale),
                doc.Parameters.BackHeight.Value / scale / 2, 55, 55, zero_back=True)

    curved_pair('Tilt', 'TiltArrows', 'Kanteln – 90°, Mittelpunkt hintere Sitzkante',
                (0, seat_top + .12, -doc.Parameters.SeatDepth.Value / scale / 2),
                doc.Parameters.SeatDepth.Value / scale, 45, 45)
    doc.recompute()
    assert len(roots) == 13
    for arrow in roots:
        assert arrow.Shape.isValid() and len(arrow.Shape.Solids) == 1, arrow.Name
        assert arrow.Shape.Volume > 0, arrow.Name
    # Restore native chair colors when generating via the GUI.
    if App.GuiUp:
        for obj in doc.Objects:
            if obj.TypeId != 'PartDesign::Body' or obj in roots:
                continue
            color = (.53, .51, .03) if 'Seam' in obj.Name else (.47, .52, .55) if 'Support' in obj.Name or 'Extension' in obj.Name else (.88, .85, .03) if 'Inset' in obj.Name else (1.0, .96, 0.0)
            obj.ViewObject.ShapeColor = color;obj.Tip.ViewObject.ShapeColor = color
            for child in obj.Group:
                if hasattr(child, 'ViewObject'):
                    child.ViewObject.Visibility = child == obj.Tip
    chair_bodies = [b for b in doc.Objects if b.TypeId == 'PartDesign::Body' and b not in roots]
    shapes = []
    for obj in chair_bodies + roots:
        shape = obj.Shape.copy();shape.Placement = obj.getGlobalPlacement();shapes.append(shape)
    result = Part.makeCompound(shapes)
    assert len(result.Solids) == 28 and result.isValid()
    result.exportStep(str(FOLDER / 'BGM-Sitz-mit-Pfeilen.step'))
    doc.saveAs(str(FOLDER / 'BGM-Sitz-mit-Pfeilen.FCStd'))
    report = {'chair_solids': len(chair_bodies), 'arrow_solids': len(roots),
              'total_solids': len(result.Solids), 'arrows': [obj.Name for obj in roots],
              'all_valid': True, 'arrow_color_rgb': RED}
    (FOLDER / 'arrows-validation.json').write_text(json.dumps(report, indent=2) + '\n')
    print('BGM_RED_ARROWS_OK', len(roots), 'arrows;', len(result.Solids), 'solids', flush=True)
    return doc


add_arrows()
