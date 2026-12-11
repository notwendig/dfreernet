"""Trace aligned chair components into editable Bezier paths, never raster SVGs."""
import io
import json
import math
import subprocess
import xml.etree.ElementTree as ET

import numpy as np
from PIL import Image, ImageFilter
from fontTools.pens.recordingPen import RecordingPen
from fontTools.svgLib.path import parse_path
from scipy.ndimage import binary_fill_holes


def vectorize(images, output, tool):
    sources = {name: np.asarray(Image.open(io.BytesIO(data)).convert('RGB')).astype(int)
               for name, data in images.items()}
    components = [
        ('backrest', 'lift.png', (76, 44, 141, 117), 1, False, False),
        ('seat', 'recline.png', (35, 112, 122, 141), 4, False, False),
        ('right-footrest', 'lift.png', (20, 140, 45, 168), 8, False, False),
        ('left-footrest', 'lift.png', (45, 140, 75, 168), 16, False, False),
        ('lift-arrow', 'lift.png', (35, 70, 55, 115), 32, True, False),
        ('tilt-arrow', 'tilt.png', (22, 65, 65, 100), 2, True, False),
        ('recline-arrow', 'recline.png', (43, 44, 90, 68), 1, True, True),
        ('right-footrest-arrow', 'legs.png', (0, 0, 0, 0), 8, True, False),
        ('left-footrest-arrow', 'legs.png', (0, 0, 0, 0), 16, True, False),
        ('right-legrest-arrow', 'legs.png', (0, 0, 0, 0), 8, True, False),
        ('left-legrest-arrow', 'legs.png', (0, 0, 0, 0), 16, True, False),
        ('leg-length-arrow', 'legs.png', (0, 0, 0, 0), 8, True, False),
    ]
    layers = []
    svg_parts = []
    for name, source, area, mask, arrow, back_arrow in components:
        if name in ('right-footrest', 'left-footrest'):
            paths = []
            palette = [('#75828c', '#9ba22b'), ('#a7b1b8', '#d0d52c'), ('#c3cbd1', '#edf431')]
            for commands, (gray, yellow) in zip(footrest_commands(name == 'left-footrest'), palette):
                layers.append(dict(name=name, mask=mask, arrow=False, back_arrow=False,
                                   gray=gray, yellow=yellow, commands=commands))
                d = ' '.join(command[0]+' '.join(str(v) for v in command[1:]) for command in commands)
                paths.append(f'<path fill="{gray}" d="{d}"/>')
            group = f'<g id="{name}">'+''.join(paths)+'</g>'
            svg_parts.append(group)
            (output/(name+'.svg')).write_text(svg_document(group))
            continue
        if arrow:
            # Normalize the tiny printed symbols into crisp, symmetric arrows.
            commands = arrow_commands(name)
            motion = 'foot' if name.endswith('footrest-arrow') else 'legs' if name.endswith('legrest-arrow') else 'length' if name == 'leg-length-arrow' else ''
            layers.append(dict(name=name, mask=mask, arrow=True, back_arrow=back_arrow, motion=motion,
                               gray='#b8bec3', yellow='#edf431', commands=commands))
            d = ' '.join(command[0]+' '.join(str(v) for v in command[1:]) for command in commands)
            group = f'<g id="{name}"><path fill="#b8bec3" d="{d}"/></g>'
            svg_parts.append(group)
            (output/(name+'.svg')).write_text(svg_document(group))
            continue
        rgb = sources[source]
        hi, lo = rgb.max(axis=2), rgb.min(axis=2)
        region = np.zeros(hi.shape, dtype=bool)
        x0, y0, x1, y1 = area
        region[y0:y1, x0:x1] = True
        silhouette = region & (lo > 70) & (hi-lo < 40)
        # Close raster pinholes before tracing; shading and seams are separate paths.
        solid = Image.fromarray((silhouette*255).astype('uint8'))
        solid = solid.filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.MinFilter(3))
        silhouette = binary_fill_holes(np.asarray(solid) > 0) & region
        shade = np.asarray(Image.fromarray(lo.astype('uint8')).filter(ImageFilter.GaussianBlur(0.7)))
        palette = [(0, '#75828c', '#9ba22b'), (115, '#9faab3', '#d0d52c'),
                   (150, '#bdc5cc', '#edf431')]
        component_paths = []
        for threshold, gray, yellow in palette:
            stencil = silhouette if threshold == 0 else silhouette & (shade > threshold)
            if not stencil.any():
                continue
            bitmap = io.BytesIO()
            Image.fromarray(np.where(stencil, 0, 255).astype('uint8')).convert('1').save(bitmap, format='PPM')
            traced = subprocess.run([tool, '--svg', '--flat', '--turdsize', '2', '--alphamax', '1.2',
                                     '--opttolerance', '0.35', '--output', '-', '-'], input=bitmap.getvalue(),
                                    check=True, capture_output=True).stdout
            root = ET.fromstring(traced)
            commands = []
            for path in root.iter('{http://www.w3.org/2000/svg}path'):
                pen = RecordingPen()
                parse_path(path.attrib['d'], pen)
                for operation, points in pen.value:
                    op = {'moveTo': 'M', 'lineTo': 'L', 'curveTo': 'C', 'closePath': 'Z'}[operation]
                    coordinates = [round(v, 3) for x, y in points for v in (x/10, 213-y/10)]
                    commands.append([op, *coordinates])
            if not commands:
                continue
            layer = dict(name=name, mask=mask, arrow=arrow, back_arrow=back_arrow,
                         gray=gray, yellow=yellow, commands=commands)
            layers.append(layer)
            d = ' '.join(command[0]+' '.join(str(v) for v in command[1:]) for command in commands)
            component_paths.append(f'<path fill="{gray}" d="{d}"/>')
        group = f'<g id="{name}">'+''.join(component_paths)+'</g>'
        svg_parts.append(group)
        (output/(name+'.svg')).write_text(svg_document(group))
    if {layer['name'] for layer in layers} != {item[0] for item in components}:
        raise ValueError('A source chair component could not be vectorized')
    (output/'seating-vectors.json').write_text(json.dumps({'version': 1, 'layers': layers}, separators=(',', ':'))+'\n')
    (output/'chair.svg').write_text(svg_document(''.join(svg_parts[:4])))
    for name, display, motion in [('chair-lift', 36, ''), ('chair-recline', 1, ''), ('chair-tilt', 7, ''),
                                  ('chair-legs', 24, 'legs'), ('chair-leg-length', 24, 'length'),
                                  ('chair-footplates', 24, 'foot'), ('chair-left-footrest', 16, 'foot'),
                                  ('chair-right-footrest', 8, 'foot')]:
        groups = {}
        for layer in layers:
            selected = display == 1 if layer['back_arrow'] else bool(layer['mask'] & display)
            if layer['arrow'] and (not selected or not motion_visible(layer.get('motion', ''), motion, display)):
                continue
            d = ' '.join(command[0]+' '.join(str(v) for v in command[1:]) for command in layer['commands'])
            color = layer['yellow'] if selected else layer['gray']
            groups.setdefault(layer['name'], []).append(f'<path fill="{color}" d="{d}"/>')
        content = ''.join(f'<g id="{part}">'+''.join(paths)+'</g>' for part, paths in groups.items())
        (output/(name+'.svg')).write_text(svg_document(content))
    return len(layers)


def svg_document(content):
    return ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="15 42 130 155">'
            '<metadata>Vectorized from the user-supplied Permobil Assignable buttons Quick start PDF, page 2.</metadata>'
            +content+'</svg>\n')


def arrow_commands(name):
    cx, cy, angle = {'lift-arrow': (44, 92, -90), 'recline-arrow': (67, 56, 0),
                     'tilt-arrow': (44, 80, -35), 'right-footrest-arrow': (35, 176, -90),
                     'left-footrest-arrow': (65, 182, -90), 'right-legrest-arrow': (35, 176, 0),
                     'left-legrest-arrow': (65, 182, 0), 'leg-length-arrow': (18.5, 147, -90)}[name]
    co, si = math.cos(math.radians(angle)), math.sin(math.radians(angle))
    commands = []
    points = [(20, 0), (10, -6), (10, -2.5), (2, -2.5), (2, 2.5), (10, 2.5), (10, 6)]
    for direction in [-1, 1]:
        for i, (x, y) in enumerate(points):
            if name.endswith(('footrest-arrow', 'legrest-arrow')) or name == 'leg-length-arrow':
                x *= 0.5
                y *= 0.5
            x *= direction
            commands.append(['M' if i == 0 else 'L', round(cx+x*co-y*si, 3), round(cy+x*si+y*co, 3)])
        commands.append(['Z'])
    return commands


def footrest_commands(left):
    # One complete, forward-facing deck and heel support, translated as a pair instead of
    # splitting the low-resolution source at a vertical pixel boundary.
    shapes = [
        [['M',39,153],['L',40.8,143.5],['C',41,141.8,43.8,141.8,44,143.5],
         ['L',44.5,152.5],['Z'],
         ['M',21.5,155.5],['C',21.5,153.7,24,152.6,27,152],['L',37.5,149.7],
         ['C',39,149.3,41,149.7,42,150.4],['L',47,153.9],['C',49.1,155.3,48.4,157.2,45.8,158.3],
         ['L',33.2,163.4],['C',31.5,164.1,29.7,164,28.1,163.4],['L',23.1,160.7],
         ['C',22,160.1,21.5,158.4,21.5,155.5],['Z']],
        [['M',23,154.9],['C',23.1,154,25,153.2,27.1,152.8],['L',38.2,150.7],
         ['C',39.4,150.5,40.1,150.9,41.2,151.6],['L',45.7,154.1],
         ['C',46.4,154.5,46,155.1,44.9,155.6],['L',32.8,160.1],
         ['C',31.7,160.5,30.5,160.6,29.5,160],['L',24,157.2],['C',23,156.7,22.7,155.7,23,154.9],['Z']],
        [['M',27,153.2],['L',38.1,151.4],['C',39,151.3,39.6,151.6,40.2,152],['L',43.8,154.1],
         ['C',44.4,154.5,44.2,154.7,43.2,155.1],['L',31.5,159.2],
         ['C',30.9,159.4,30.4,159.4,29.8,159.1],['L',25.1,156.4],
         ['C',24,155.7,24.9,153.9,27,153.2],['Z']],
    ]
    if left:
        shapes = [[[command[0], *[round(v+(30 if i % 2 == 0 else 6), 3)
                                  for i, v in enumerate(command[1:])]] for command in shape] for shape in shapes]
    return shapes


def motion_visible(role, motion, display):
    if role == 'foot':
        return motion not in ('legs', 'length') and not display & ~24
    if role == 'legs':
        return motion in ('legs', 'length')
    if role == 'length':
        return motion == 'length'
    return True
