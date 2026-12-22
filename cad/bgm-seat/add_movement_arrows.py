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

    def flat_head(group, name, apex, tangent):
        head = doc.addObject('Part::Wedge', name)
        head.Label = 'Flache Pfeilspitze – Breite, Länge und Dicke'
        group.addObject(head)
        bounds = {
            'Xmin': -lift_head_radius, 'Xmax': lift_head_radius,
            'Ymax': lift_head_length,
            'Zmin': -lift_shaft, 'Zmax': lift_shaft,
            'Z2min': -lift_shaft, 'Z2max': lift_shaft,
        }
        for prop, bound in bounds.items():
            head.setExpression(prop, f'{bound} * {u}')
        head.X2min = head.X2max = 0
        # The wedge extrudes in its local Z direction, across the chair.
        across = App.Vector(1, 0, 0)
        head.Placement = App.Placement(
            apex - tangent * (lift_head_length * scale),
            App.Rotation(tangent.cross(across), tangent, across, 'ZYX'))
        return head

    def fuse(group, name, label, shaft, heads):
        arrow = doc.addObject('Part::MultiFuse', name)
        arrow.Label = label + ' (rot)'
        group.addObject(arrow)
        for component in [shaft, *heads]:
            red(component)
        arrow.Shapes = [shaft, *heads]
        arrow.Refine = True
        doc.recompute()
        red(arrow)
        if App.GuiUp:
            for component in arrow.Shapes:
                component.ViewObject.Visibility = False
        roots.append(arrow)
        return arrow

    def pair(name, label, position, direction, size):
        group = doc.addObject('App::Part', name)
        group.Label = label
        root.addObject(group)
        size *= 1.18
        origin, axis = cad(position, scale), cad(direction, 1)
        for sign, suffix in [(1, 'Positive'), (-1, 'Negative')]:
            tangent = sign * axis
            shaft = doc.addObject('Part::Cylinder', name + suffix + 'Shaft')
            shaft.Label = 'Runder Pfeilschaft – Radius und Länge'
            group.addObject(shaft)
            shaft.setExpression('Radius', f'{lift_shaft} * {u}')
            shaft.setExpression('Height', f'{size * .22} * {u}')
            shaft.Placement = App.Placement(origin + tangent * (.14 * size * scale),
                                            App.Rotation(App.Vector(0, 0, 1), tangent))
            apex = origin + tangent * ((.30 * size + lift_head_length) * scale)
            head = flat_head(group, name + suffix + 'Head', apex, tangent)
            fuse(group, name + suffix, label + (' +' if sign > 0 else ' −'), shaft, [head])

    def curved_pair(prefix, group_name, label, position, radius_units, middle_degrees,
                    half_span_degrees, zero_back=False, continuous_clockwise=False):
        group = doc.addObject('App::Part', group_name)
        group.Label = label
        root.addObject(group)
        radius = radius_units * scale
        centre = cad(position, scale)
        y_sign = 1 if zero_back else -1
        frame = App.Rotation(App.Vector(0, y_sign, 0), App.Vector(0, 0, 1),
                             App.Vector(y_sign, 0, 0), 'ZXY')
        middle = math.radians(middle_degrees)
        half_span = math.radians(half_span_degrees)
        sweep_degrees = 2 * half_span_degrees - 360 if continuous_clockwise else 2 * half_span_degrees
        # Continue a little into the wedges so the components form one solid.
        trim = (lift_head_length - lift_shaft) / radius_units

        def tip(angle, travel_sign, suffix):
            tangent = travel_sign * App.Vector(0, -y_sign * math.sin(angle), math.cos(angle))
            apex = centre + App.Vector(0, y_sign * radius * math.cos(angle), radius * math.sin(angle))
            return flat_head(group, prefix + suffix + 'Head', apex, tangent), tangent

        if continuous_clockwise:
            start = middle - half_span
            end = start + math.radians(sweep_degrees)
            first, _ = tip(start, 1, 'Negative')
            last, tangent = tip(end, -1, 'Positive')
            components = [('Positive', start - trim, end + trim, [first, last], tangent)]
        else:
            components = []
            for sign, suffix in [(1, 'Positive'), (-1, 'Negative')]:
                end = middle + sign * half_span
                head, tangent = tip(end, sign, suffix)
                components.append((suffix, middle + sign * math.radians(7),
                                   end - sign * trim, [head], tangent))

        for suffix, start, end, heads, tangent in components:
            lo, hi = sorted((start, end))
            shaft = doc.addObject('Part::Torus', prefix + suffix + 'Shaft')
            shaft.Label = 'Runder gebogener Pfeilschaft – Radien und Winkel'
            group.addObject(shaft)
            shaft.setExpression('Radius1', f'{radius_units} * {u}')
            shaft.setExpression('Radius2', f'{lift_shaft} * {u}')
            shaft.Angle3 = math.degrees(hi - lo)
            shaft.Placement = App.Placement(centre, frame.multiply(
                App.Rotation(App.Vector(0, 0, 1), math.degrees(lo))))
            arrow = fuse(group, prefix + 'Arrow' + suffix, label, shaft, heads)
            properties = [
                ('Vector', 'ArcCentre', centre),
                ('Angle', 'ArcSpanDegrees', abs(sweep_degrees)),
                ('Angle', 'SweepDegrees', sweep_degrees),
                ('Angle', 'StartDegrees', middle_degrees - half_span_degrees),
                ('Angle', 'EndDegrees', middle_degrees + half_span_degrees),
                ('Bool', 'SingleDirection', not continuous_clockwise),
                ('String', 'RotationDirection', 'bidirectional' if continuous_clockwise else
                 'counterclockwise' if suffix == 'Positive' else 'clockwise'),
                ('Vector', 'AngleZeroDirection', App.Vector(0, y_sign, 0)),
                ('Vector', 'AngleNinetyDirection', App.Vector(0, 0, 1)),
                ('Vector', 'TipDirection', tangent),
            ]
            for kind, prop, value in properties:
                arrow.addProperty('App::Property' + kind, prop, 'BGM')
                setattr(arrow, prop, value)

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
    curved_pair('Legrest', 'LegrestArrows', 'Beinstützen – mittig, zwei Spitzen, −90° bis 180°',
                ((doc.LeftSupport.getGlobalPlacement().Base.x + doc.RightSupport.getGlobalPlacement().Base.x) / scale / 2, upper / scale, -support.y / scale),
                (upper - lower) / scale / 2, 45, 135, zero_back=True, continuous_clockwise=True)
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
        for arrow in roots:
            red(arrow)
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
