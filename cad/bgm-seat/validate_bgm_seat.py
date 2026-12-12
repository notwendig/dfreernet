"""Reopen the delivered FCStd and verify geometry plus parameter changes."""
import json
from pathlib import Path
import FreeCAD as App
import Part

folder = Path(__file__).resolve().parent / 'output'
doc = App.openDocument(str(folder / 'BGM-Sitz.FCStd'))
doc.recompute()
bodies = [obj for obj in doc.Objects if obj.TypeId == 'PartDesign::Body']
assert len(bodies) == 15
assert all(b.Shape.isValid() and len(b.Shape.Solids) == 1 for b in bodies)
print('BASE_AXIS', doc.SeatTilt.Placement.Rotation.Axis, doc.LeftFootHinge.Placement.Rotation.Axis)
assert abs(doc.SeatBox.Length.Value - 425) < 1e-6
assert doc.Seat.Shape.Volume > 0
before = doc.Seat.Shape.Volume
doc.Parameters.set('B2', '300 mm');doc.recompute()
assert abs(doc.SeatBox.Length.Value - 510) < 1e-6
assert abs(doc.Seat.Shape.Volume / before - (300 / 250) ** 3) < 1e-6
assert all(b.Shape.isValid() for b in bodies)
doc.Parameters.set('B2', '250 mm');doc.recompute()
# Test adjustment axes, not just stored property values.
doc.Parameters.set('B17', '20 deg');doc.Parameters.set('B18', '30 deg');doc.recompute()
print('ADJUSTED_AXIS', doc.SeatTilt.Placement.Rotation.Axis, doc.LeftFootHinge.Placement.Rotation.Axis)
for joint, degrees in [(doc.SeatTilt, 20), (doc.LeftFootHinge, 30)]:
    v = joint.Placement.Rotation.multVec(App.Vector(0, -100, 0))
    assert v.z > 1, (joint.Name, joint.Placement.Rotation, v)
    assert abs(v.x) < 1e-6, (joint.Name, v)
    assert abs(abs(joint.Placement.Rotation.Angle) * 180 / 3.141592653589793 - degrees) < 1e-6
assert all(b.Shape.isValid() for b in bodies)
step = Part.read(str(folder / 'BGM-Sitz.step'))
assert step.isValid() and len(step.Solids) == 15
assert abs(step.BoundBox.XLength - 425) < 1e-4
(folder / 'editability-check.json').write_text(json.dumps({'solids': 15, 'scale_change': 'passed', 'tilt_and_foot_joints': 'passed', 'step_roundtrip': 'passed'}, indent=2) + '\n')
print('BGM_FREECAD_VALIDATION_OK: 15 solids; scale, joints and STEP roundtrip verified', flush=True)
App.closeDocument(doc.Name)
