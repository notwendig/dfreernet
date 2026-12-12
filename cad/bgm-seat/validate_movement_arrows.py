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
lift_centre = (doc.LiftArrowsPositive.Placement.Base + doc.LiftArrowsNegative.Placement.Base) / 2
length_centre = (doc.LegLengthArrowsPositive.Placement.Base + doc.LegLengthArrowsNegative.Placement.Base) / 2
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
reference_head = doc.LiftArrowsPositiveHead.Radius1.Value
shafts = [o for o in doc.Objects if o.Name.endswith('Shaft')]
heads = [o for o in doc.Objects if o.Name.endswith('Head')]
assert len(shafts) == len(heads) == 13
for shaft in shafts:
    radius = shaft.Radius2.Value if shaft.TypeId == 'Part::Torus' else shaft.Radius.Value
    assert abs(radius - reference_radius) < 1e-6, shaft.Name
for head in heads:
    assert abs(head.Radius1.Value - reference_head) < 1e-6, head.Name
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
    tip = head.Placement.multVec(App.Vector(0, 0, head.Height.Value))
    assert abs(radius - doc.Parameters.BackHeight.Value / 2) < 1e-6
    expected_tip = expected_axis + App.Vector(0, radius * math.cos(math.radians(degrees)), radius * math.sin(math.radians(degrees)))
    assert (tip - expected_tip).Length < 1e-6
# Narrower braces and exactly one legrest arc, centered on the upper axis.
assert doc.Parameters.BraceSpacing.Value < doc.Parameters.FootSpacing.Value
assert abs(doc.LeftSupport.getGlobalPlacement().Base.x - doc.Parameters.BraceSpacing.Value / 2) < 1e-6
assert abs(doc.RightExtension.getGlobalPlacement().Base.x + doc.Parameters.BraceSpacing.Value / 2) < 1e-6
arc = doc.LegrestArrowPositive
assert arc.SingleDirection and not doc.getObject('LegrestArrowNegative')
assert arc.RotationDirection == 'clockwise'
assert abs(arc.SweepDegrees.Value + 90) < 1e-6 and abs(arc.ArcSpanDegrees.Value - 90) < 1e-6
assert abs(arc.ArcCentre.x - (doc.LeftSupport.getGlobalPlacement().Base.x + doc.RightSupport.getGlobalPlacement().Base.x) / 2) < 1e-6
assert abs(arc.StartDegrees.Value + 90) < 1e-6 and abs(arc.EndDegrees.Value - 180) < 1e-6
upper = doc.LeftSupport.getGlobalPlacement().Base.z + doc.LeftSupportBox.Height.Value / 2
lower = doc.LeftExtension.getGlobalPlacement().Base.z - doc.LeftExtensionBox.Height.Value / 2
assert abs(arc.ArcCentre.z - upper) < 1e-6
assert abs(doc.LegrestPositiveShaft.Radius1.Value - (upper - lower) / 2) < 1e-6
# Native cylinder/cone features really recompute when edited.
head = doc.LiftArrowsPositiveHead
before = doc.LiftArrowsPositive.Shape.Volume
height = head.Height.Value
head.setExpression('Height', None);head.Height = height + 10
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
    'arrow_solids': 13, 'total_step_solids': 28, 'all_valid': True,
    'straight_arrow_edit': 'passed', 'curved_arrow_edit': 'passed',
    'original_cad_source_unchanged': True}, indent=2) + '\n')
print('BGM_RED_ARROWS_VALIDATION_OK: 13 arrows, 28 STEP solids, edits verified', flush=True)
App.closeDocument(doc.Name)
