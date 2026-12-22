"""Reopen the red-arrow variant and verify all solids and editable features."""
from pathlib import Path
import hashlib
import json
import math
import FreeCAD as App
import Part

folder = Path(__file__).resolve().parent / 'output'
report = json.loads((folder / 'arrows-validation.json').read_text())
doc = App.openDocument(str(folder / 'BGM-Sitz-mit-Pfeilen.FCStd'))
doc.recompute()
assert len(report['arrows']) == 13
for name in report['arrows']:
    obj = doc.getObject(name)
    assert obj and obj.Shape.isValid() and len(obj.Shape.Solids) == 1, name
# Both direction pairs are centered on their corresponding surfaces.
lift_centre = (doc.LiftArrowsPositiveShaft.Placement.Base + doc.LiftArrowsNegativeShaft.Placement.Base) / 2
length_centre = (doc.LegLengthArrowsPositiveShaft.Placement.Base + doc.LegLengthArrowsNegativeShaft.Placement.Base) / 2
assert abs(lift_centre.x) < 1e-6 and abs(lift_centre.y) < 1e-6
assert abs(lift_centre.z - doc.Parameters.SeatHeight.Value - doc.Parameters.SeatThickness.Value / 2 - .6 * doc.Parameters.UnitScale.Value) < 1e-6
assert abs(length_centre.x) < 1e-6
assert abs(length_centre.z - .9 * doc.Parameters.UnitScale.Value) < 1e-6
# Curved tilt arrows are centered over the cushion; foot arcs over each plate.
for suffix in ['Positive', 'Negative']:
    tilt = doc.getObject('TiltArrow' + suffix)
    assert abs(tilt.ArcCentre.x) < 1e-6
    assert abs(tilt.ArcCentre.y - doc.Parameters.SeatDepth.Value / 2) < 1e-6
    assert abs(tilt.ArcSpanDegrees.Value - 90) < 1e-6
    assert tilt.ArcCentre.z > doc.Parameters.SeatHeight.Value + doc.Parameters.SeatThickness.Value / 2
for side, sign in [('Left', 1), ('Right', -1)]:
    arrow = doc.getObject(side + 'FootArrowPositive')
    assert abs(arrow.ArcCentre.x - sign * doc.Parameters.FootSpacing.Value / 2) < 1e-6
    assert arrow.ArcCentre.z > doc.Parameters.FootHeight.Value
    plate = doc.getObject(side + 'Footplate').getGlobalPlacement().Base
    rear_y = plate.y + doc.Parameters.FootDepth.Value / 2
    assert abs(arrow.ArcCentre.y - rear_y) < 1e-6
    assert abs(arrow.ArcSpanDegrees.Value - 90) < 1e-6
    assert abs(doc.getObject(side + 'FootPositiveShaft').Radius1.Value - doc.Parameters.FootDepth.Value) < 1e-6
    assert arrow.TipDirection.y > .9  # +CAD Y is backward.
    assert abs(arrow.TipDirection.z) < 1e-6
# Every shaft/head has the same thickness as the lift arrows.
reference_radius = doc.LiftArrowsPositiveShaft.Radius.Value
reference_head = doc.LiftArrowsPositiveHead
head_bounds = ('Xmin', 'Xmax', 'Ymin', 'Ymax', 'Zmin', 'Zmax', 'Z2min', 'Z2max')
shafts = [o for o in doc.Objects if o.Name.endswith('Shaft')]
heads = [o for o in doc.Objects if o.Name.endswith('Head')]
assert len(shafts) == 13 and len(heads) == 14
for shaft in shafts:
    radius = shaft.Radius2.Value if shaft.TypeId == 'Part::Torus' else shaft.Radius.Value
    assert abs(radius - reference_radius) < 1e-6, shaft.Name
for head in heads:
    assert head.TypeId == 'Part::Wedge' and head.Shape.isValid(), head.Name
    assert head.X2min.Value == head.X2max.Value == 0, head.Name
    for prop in head_bounds:
        assert abs(getattr(head, prop).Value - getattr(reference_head, prop).Value) < 1e-6, head.Name
back_axis = doc.BackCushion.getGlobalPlacement().multVec(App.Vector(0, 0, -doc.Parameters.BackHeight.Value / 2))
for suffix, degrees in [('Positive', 110), ('Negative', 0)]:
    arrow = doc.getObject('ReclineArrow' + suffix)
    expected_axis = back_axis + App.Vector(doc.Parameters.BackWidth.Value / 2 + .25 * doc.Parameters.UnitScale.Value, 0, 0)
    assert (arrow.ArcCentre - expected_axis).Length < 1e-6
    assert arrow.AngleZeroDirection == App.Vector(0, 1, 0)
    assert arrow.AngleNinetyDirection == App.Vector(0, 0, 1)
    assert abs(arrow.ArcSpanDegrees.Value - 110) < 1e-6
    head = doc.getObject('Recline' + suffix + 'Head')
    radius = doc.getObject('Recline' + suffix + 'Shaft').Radius1.Value
    tip = head.Placement.multVec(App.Vector(0, head.Ymax.Value, 0))
    assert abs(radius - doc.Parameters.BackHeight.Value / 2) < 1e-6
    expected_tip = expected_axis + App.Vector(0, radius * math.cos(math.radians(degrees)), radius * math.sin(math.radians(degrees)))
    assert (tip - expected_tip).Length < 1e-6
# Narrower braces and exactly one legrest arc, centered on the upper axis.
assert doc.Parameters.BraceSpacing.Value < doc.Parameters.FootSpacing.Value
assert abs(doc.LeftSupport.getGlobalPlacement().Base.x - doc.Parameters.BraceSpacing.Value / 2) < 1e-6
assert abs(doc.RightExtension.getGlobalPlacement().Base.x + doc.Parameters.BraceSpacing.Value / 2) < 1e-6
arc = doc.LegrestArrowPositive
assert not arc.SingleDirection and not doc.getObject('LegrestArrowNegative')
assert arc.RotationDirection == 'bidirectional'
assert {obj.Name for obj in arc.Shapes} == {'LegrestPositiveShaft', 'LegrestPositiveHead', 'LegrestNegativeHead'}
assert abs(arc.SweepDegrees.Value + 90) < 1e-6 and abs(arc.ArcSpanDegrees.Value - 90) < 1e-6
assert abs(arc.ArcCentre.x - (doc.LeftSupport.getGlobalPlacement().Base.x + doc.RightSupport.getGlobalPlacement().Base.x) / 2) < 1e-6
assert abs(arc.StartDegrees.Value + 90) < 1e-6 and abs(arc.EndDegrees.Value - 180) < 1e-6
upper = doc.LeftSupport.getGlobalPlacement().Base.z + doc.LeftSupportBox.Height.Value / 2
lower = doc.LeftExtension.getGlobalPlacement().Base.z - doc.LeftExtensionBox.Height.Value / 2
assert abs(arc.ArcCentre.z - upper) < 1e-6
assert abs(doc.LegrestPositiveShaft.Radius1.Value - (upper - lower) / 2) < 1e-6
# Both legrest tips terminate at the original angles and point outward.
legrest_radius = doc.LegrestPositiveShaft.Radius1.Value
for label, offset, direction in [
    ('Negative', App.Vector(0, 0, -legrest_radius), App.Vector(0, 1, 0)),
    ('Positive', App.Vector(0, -legrest_radius, 0), App.Vector(0, 0, 1)),
]:
    head = doc.getObject('Legrest' + label + 'Head')
    apex = head.Placement.multVec(App.Vector(0, head.Ymax.Value, 0))
    assert (apex - arc.ArcCentre - offset).Length < 1e-6
    assert (head.Placement.Rotation.multVec(App.Vector(0, 1, 0)) - direction).Length < 1e-6
# Native cylinder/wedge and torus features recompute when edited.
head = doc.LiftArrowsPositiveHead
before = doc.LiftArrowsPositive.Shape.Volume
length = head.Ymax.Value
head.setExpression('Ymax', None);head.Ymax = length + 10
doc.recompute()
assert doc.LiftArrowsPositive.Shape.isValid()
assert doc.LiftArrowsPositive.Shape.Volume > before
shaft = doc.TiltPositiveShaft
shaft.setExpression('Radius2', None);shaft.Radius2 = shaft.Radius2.Value + 1
doc.recompute()
assert doc.TiltArrowPositive.Shape.isValid() and len(doc.TiltArrowPositive.Shape.Solids) == 1
step = Part.read(str(folder / 'BGM-Sitz-mit-Pfeilen.step'))
assert step.isValid() and len(step.Solids) == 28
# The BGM's original source and embedded mesh stay consistent.
project = Path(__file__).resolve().parents[2]
mesh = json.loads((project / 'qt_attendant/assets/bgm-seat.json').read_text())
assert hashlib.sha256((folder / 'BGM-Sitz.FCStd').read_bytes()).hexdigest() == mesh['sourceSha256']
(folder / 'arrows-editability-check.json').write_text(json.dumps({
    'arrow_solids': 13, 'flat_arrowheads': 14, 'total_step_solids': 28, 'all_valid': True,
    'straight_arrow_edit': 'passed', 'curved_arrow_edit': 'passed',
    'original_cad_source_unchanged': True}, indent=2) + '\n')
print('BGM_RED_ARROWS_VALIDATION_OK: 13 arrows, 28 STEP solids, edits verified', flush=True)
App.closeDocument(doc.Name)
