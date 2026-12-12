"""Export the actual FCStd fillet bodies as embedded Qt 3D meshes.

Run from the project root using:
flatpak run --command=FreeCADCmd org.freecad.FreeCAD "$PWD/cad/bgm-seat/export_bgm_mesh.py"
"""
import hashlib
import json
from pathlib import Path

import FreeCAD as App
import MeshPart

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / 'cad/bgm-seat/output/BGM-Sitz.FCStd'
OUTPUT = ROOT / 'qt_attendant/assets/bgm-seat.json'
TOLERANCE_MM = 0.3


def vector(value, scale=1.0):
    # CAD X/Y/Z -> Qt X/Y/Z: left/up/forward, preserving handedness.
    return [round(value.x / scale, 6), round(value.z / scale, 6), round(-value.y / scale, 6)]


def pose(value, scale):
    x, y, z, w = value.Rotation.Q
    return {'position': vector(value.Base, scale),
            'rotation': [round(w, 8), round(x, 8), round(z, 8), round(-y, 8)]}


def export():
    doc = App.openDocument(str(SOURCE))
    doc.recompute()
    scale = doc.Parameters.UnitScale.Value
    parents = [('SeatTilt', 'cadSeatGroup', ''),
               ('Backrest', 'backrestPivot', 'SeatTilt'),
               ('LeftFootHinge', 'leftFootPivot', 'SeatTilt'),
               ('RightFootHinge', 'rightFootPivot', 'SeatTilt')]
    group_names = {cad: name for cad, name, _ in parents}
    groups = []
    for cad, name, parent in parents:
        obj = doc.getObject(cad)
        placement = obj.getGlobalPlacement()
        if parent:
            placement = doc.getObject(parent).getGlobalPlacement().inverse().multiply(placement)
        groups.append({'name': name, 'parent': group_names.get(parent, ''), **pose(placement, scale)})
    mapping = [
        ('Seat', 'seat', 'SeatTilt', 4, '', False),
        ('SeatSeamLeft', 'seatSeamLeft', 'SeatTilt', 4, '', True),
        ('SeatSeamRight', 'seatSeamRight', 'SeatTilt', 4, '', True),
        ('BackCushion', 'backrest', 'Backrest', 1, '', False),
        ('BackSeamLeft', 'backrestSeamLeft', 'Backrest', 1, '', True),
        ('BackSeamRight', 'backrestSeamRight', 'Backrest', 1, '', True),
        ('BackSeamCross', 'backrestCrossSeam', 'Backrest', 1, '', True),
    ]
    for side, prefix, mask in [('Left', 'left', 16), ('Right', 'right', 8)]:
        mapping += [(side + 'Support', prefix + 'LegSupport', 'SeatTilt', mask, 'elevate', False),
                    (side + 'Extension', prefix + 'LegExtension', 'SeatTilt', mask, 'legs', False),
                    (side + 'Footplate', prefix + 'Footplate', side + 'FootHinge', mask, '', False),
                    (side + 'FootInset', prefix + 'FootplateInset', side + 'FootHinge', mask, '', True)]
    parts = []
    for cad, name, parent, mask, role, seam in mapping:
        obj = doc.getObject(cad)
        shape = obj.Tip.Shape
        if not shape.isValid() or len(shape.Solids) != 1:
            raise ValueError(f'Invalid CAD body: {cad}')
        vertices = []
        for face in shape.Faces:
            mesh = MeshPart.meshFromShape(Shape=face, LinearDeflection=TOLERANCE_MM,
                                          AngularDeflection=0.35, Relative=False)
            points, triangles = mesh.Topology
            normals = [face.normalAt(*face.Surface.parameter(p)) for p in points]
            for triangle in triangles:
                a, b, c = triangle
                cross = (points[b] - points[a]).cross(points[c] - points[a])
                if cross.Length < 1e-12:
                    continue
                if cross.dot(normals[a] + normals[b] + normals[c]) < 0:
                    b, c = c, b
                for index in (a, b, c):
                    normal = normals[index]
                    normal.normalize()
                    vertices += vector(points[index], scale) + vector(normal)
        placement = doc.getObject(parent).getGlobalPlacement().inverse().multiply(obj.getGlobalPlacement())
        parts.append({'name': name, 'cadName': cad, 'parent': group_names[parent],
            'mask': mask, 'role': role, 'gray': '#7b8b99' if seam else '#b5c3cf',
            'gold': '#d9e52e' if name.endswith('FootplateInset') else '#a7b322' if seam else '#edf431',
            'seam': seam, **pose(placement, scale), 'vertices': vertices})
    data = {'version': 1, 'source': 'cad/bgm-seat/output/BGM-Sitz.FCStd',
        'sourceSha256': hashlib.sha256(SOURCE.read_bytes()).hexdigest(),
        'toleranceMm': TOLERANCE_MM, 'mmPerSceneUnit': scale,
        'groups': groups, 'parts': parts,
        'anchors': {'seatPosition': vector(App.Vector(0, 0, doc.Parameters.SeatHeight.Value), scale),
                    'seatTop': round((doc.Parameters.SeatHeight.Value + doc.Parameters.SeatThickness.Value / 2) / scale, 6),
                    'seatDepth': round(doc.Parameters.SeatDepth.Value / scale, 6)}}
    assert len(parts) == 15 and all(p['vertices'] and len(p['vertices']) % 18 == 0 for p in parts)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    OUTPUT.write_text(json.dumps(data, separators=(',', ':'), allow_nan=False) + '\n')
    App.closeDocument(doc.Name)
    print('BGM_CAD_MESH_OK', len(parts), 'bodies', sum(len(p['vertices']) // 18 for p in parts), 'triangles', OUTPUT, flush=True)


export()
