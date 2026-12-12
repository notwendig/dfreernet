#!/usr/bin/env python3
"""PNG -> editable path-only SVG, including a vector mask for partial alpha."""
from __future__ import annotations

import argparse
import copy
import math
import os
from pathlib import Path
import re
import sys
import tempfile
import xml.etree.ElementTree as ET

SVG = 'http://www.w3.org/2000/svg'
ET.register_namespace('', SVG)


def tag(name):
    return f'{{{SVG}}}{name}'


def number(low, high, integer=False):
    def parse(value):
        try:
            result = int(value) if integer else float(value)
        except ValueError as exc:
            raise argparse.ArgumentTypeError('Ungültige Zahl') from exc
        if not math.isfinite(result) or not low <= result <= high:
            raise argparse.ArgumentTypeError(f'Erwartet: {low} bis {high}')
        return result
    return parse


def dependencies():
    try:
        import vtracer
        from PIL import Image, ImageOps
    except ImportError as exc:
        raise RuntimeError('Abhängigkeiten fehlen: zuerst ./install.sh ausführen.') from exc
    if not hasattr(vtracer, 'Config'):
        raise RuntimeError('VTracer 1.0 wird benötigt: ./install.sh erneut ausführen.')
    return vtracer, Image, ImageOps


def trace(image, config, vtracer):
    # Transparent padding also makes 1x1 input and edge-touching shapes safe.
    from PIL import Image
    padded = Image.new('RGBA', (image.width + 4, image.height + 4))
    padded.paste(image, (2, 2))
    root = ET.fromstring(vtracer.convert_pixels(
        padded.tobytes(), padded.width, padded.height, config))
    paths = []
    for child in root:
        if child.tag != tag('path'):
            raise ValueError('VTracer hat ein unerwartetes SVG-Element erzeugt.')
        path = copy.deepcopy(child)
        path.set('transform', 'translate(-2 -2) ' + path.get('transform', ''))
        paths.append(path)
    return paths


def path_area(data):
    """Exact signed area for VTracer's unoptimized absolute M/L/C/Z paths."""
    tokens = re.findall(r'[MLCZ]|[-+]?(?:\d*\.\d+|\d+\.?\d*)(?:[eE][-+]?\d+)?', data)
    if re.search(r'[a-zA-Z]', re.sub(r'[eE][-+]?\d+', '', data).translate(str.maketrans('', '', 'MLCZ'))):
        raise ValueError('Unerwarteter Pfadbefehl im Flächenfilter')
    index = 0
    current = start = (0.0, 0.0)
    total = 0.0
    command = None
    while index < len(tokens):
        if tokens[index] in {'M', 'L', 'C', 'Z'}:
            command = tokens[index]
            index += 1
        if command == 'Z':
            total += (current[0] * start[1] - current[1] * start[0]) / 2
            current = start
            command = None
            continue
        count = {'M': 2, 'L': 2, 'C': 6}.get(command)
        if count is None:
            raise ValueError('Ungültiger VTracer-Pfad')
        values = list(map(float, tokens[index:index + count]))
        if len(values) != count:
            raise ValueError('Unvollständiger VTracer-Pfad')
        index += count
        end = tuple(values[-2:])
        if command == 'M':
            start = end
            command = 'L'
        elif command == 'L':
            total += (current[0] * end[1] - current[1] * end[0]) / 2
        else:
            # Integrate (x*y' - y*x')/2 along the cubic Bézier exactly.
            polys = []
            for axis in (0, 1):
                a, b, c, d = current[axis], values[axis], values[axis + 2], end[axis]
                polys.append([a, 3 * (b - a), 3 * (a - 2 * b + c), -a + 3 * b - 3 * c + d])
            x, y = polys
            total += sum((x[i] * j * y[j] - y[i] * j * x[j]) / (i + j)
                         for i in range(4) for j in range(1, 4)) / 2
        current = end
    return abs(total)


def validate_svg(data):
    """Reject raster payloads, external resources and non-vector content."""
    if isinstance(data, Path):
        data = data.read_bytes()
    raw = data.encode() if isinstance(data, str) else data
    if b'<!DOCTYPE' in raw.upper() or b'<!ENTITY' in raw.upper():
        raise ValueError('DTD und Entities sind nicht erlaubt')
    root = ET.fromstring(data)
    if root.tag != tag('svg'):
        raise ValueError('Kein SVG-Dokument')
    box = [float(v) for v in root.get('viewBox', '').split()]
    if len(box) != 4 or not all(math.isfinite(v) for v in box) or min(box[2:]) <= 0:
        raise ValueError('Ungültige oder fehlende viewBox')
    allowed = {'svg', 'g', 'defs', 'mask', 'path', 'title', 'desc'}
    attrs = {'version', 'width', 'height', 'viewBox', 'preserveAspectRatio',
             'id', 'mask', 'maskUnits', 'maskContentUnits', 'x', 'y', 'fill',
             'fill-rule', 'd', 'transform', 'color-interpolation'}
    paths = commands = 0
    colors = set()
    for element in root.iter():
        if element.tag not in {tag(name) for name in allowed}:
            raise ValueError(f'Nicht erlaubtes Element: {element.tag}')
        for key, value in element.attrib.items():
            if key not in attrs or ('url(' in value and value != 'url(#alpha)'):
                raise ValueError(f'Nicht erlaubtes Attribut: {key}')
            if 'data:' in value.lower() or 'base64' in value.lower():
                raise ValueError('Eingebettete Daten sind nicht erlaubt')
        if element.tag == tag('path'):
            d = element.get('d', '')
            if not d.strip() or re.search(r'[^MmLlHhVvCcSsQqTtAaZz0-9eE+.,\s-]', d):
                raise ValueError('Ungültige Pfaddaten')
            if not all(math.isfinite(float(v)) for v in re.findall(
                    r'[-+]?(?:\d*\.\d+|\d+\.?\d*)(?:[eE][-+]?\d+)?', d)):
                raise ValueError('Nicht endliche Pfadkoordinaten')
            paths += 1
            commands += len(re.findall(r'[MmLlHhVvCcSsQqTtAaZz]', d))
            colors.add(element.get('fill', 'black'))
    return {'paths': paths, 'commands': commands, 'colors': len(colors)}


def convert(source, args):
    vtracer, Image, ImageOps = dependencies()
    with Image.open(source) as opened:
        if opened.format != 'PNG':
            raise ValueError('Die Eingabe ist keine PNG-Datei')
        if opened.width * opened.height > args.max_pixels:
            raise ValueError(f'Bild überschreitet --max-pixels ({args.max_pixels})')
        if getattr(opened, 'n_frames', 1) != 1:
            raise ValueError('Animierte PNGs werden nicht stillschweigend reduziert')
        image = opened.convert('RGBA')
    width, height = image.size
    root = ET.Element(tag('svg'), {'version': '1.1', 'width': str(width),
        'height': str(height), 'viewBox': f'0 0 {width} {height}',
        'preserveAspectRatio': 'xMidYMid meet'})
    ET.SubElement(root, tag('title')).text = source.stem
    ET.SubElement(root, tag('desc')).text = 'VTracer: editable vector paths; no raster data.'
    alpha = image.getchannel('A')
    if alpha.getextrema()[1] == 0:
        return ET.tostring(root, encoding='utf-8', xml_declaration=True)
    detail = {'low': (8, 2.0, 6.0), 'balanced': (3, 0.8, 4.0), 'high': (0, 0.15, 3.5)}[args.detail]
    speckle = detail[0] if args.speckle is None else args.speckle
    smoothing = detail[1] if args.smoothing is None else args.smoothing
    config = vtracer.Config(mode='spline', hierarchical='cutout',
        color_precision=args.accuracy, layer_difference=0,
        filter_speckle=speckle, simplify=smoothing,
        corner_threshold=60, length_threshold=detail[2], max_iterations=10,
        splice_threshold=45, path_precision=args.precision,
        max_colors=args.colors or None, optimize=0)
    if args.mode == 'mono':
        gray = ImageOps.grayscale(image)
        image = Image.merge('RGB', [gray.point(lambda v: 0 if v < args.threshold else 255)] * 3).convert('RGBA')
    # VTracer ignores intermediate opacity. Trace color with binary alpha, then
    # apply a separate grayscale vector mask with the original 8-bit alpha.
    image.putalpha(alpha.point(lambda value: 255 if value else 0))
    group_attrs = {}
    histogram = alpha.histogram()
    if any(histogram[1:255]):
        defs = ET.SubElement(root, tag('defs'))
        mask = ET.SubElement(defs, tag('mask'), {'id': 'alpha', 'x': '0', 'y': '0',
            'width': str(width), 'height': str(height), 'maskUnits': 'userSpaceOnUse',
            'maskContentUnits': 'userSpaceOnUse', 'color-interpolation': 'sRGB'})
        opacity = Image.merge('RGB', [alpha] * 3).convert('RGBA')
        mask_config = vtracer.Config(mode='spline', hierarchical='cutout',
            color_precision=8, layer_difference=0, filter_speckle=0,
            simplify=min(smoothing, 0.15), length_threshold=3.5,
            path_precision=args.precision, optimize=1)
        mask.extend(trace(opacity, mask_config, vtracer))
        group_attrs['mask'] = 'url(#alpha)'
    group = ET.SubElement(root, tag('g'), group_attrs)
    paths = trace(image, config, vtracer)
    # VTracer's clustering filter alone can retain isolated tiny color islands.
    # An additional exact Bézier-area filter makes --speckle reliable.
    group.extend(path for path in paths if not speckle or path_area(path.get('d', '')) >= speckle)
    data = ET.tostring(root, encoding='utf-8', xml_declaration=True)
    validate_svg(data)
    return data


def write_atomic(destination, data, overwrite):
    destination.parent.mkdir(parents=True, exist_ok=True)
    if destination.is_symlink():
        raise ValueError('SVG-Ausgabe darf kein symbolischer Link sein')
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=destination.parent, prefix='.png-to-svg-', delete=False) as handle:
            temporary = Path(handle.name)
            handle.write(data)
            handle.flush()
            os.fsync(handle.fileno())
        if overwrite:
            os.replace(temporary, destination)
        else:
            # Atomic no-clobber publication; concurrent runs cannot overwrite.
            os.link(temporary, destination)
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def plan(inputs, output, recursive):
    jobs = []
    single = len(inputs) == 1 and inputs[0].is_file()
    if output and output.is_file() and output.suffix.lower() != '.svg':
        raise ValueError('Eine Ausgabedatei muss die Endung .svg haben')
    if output and output.suffix.lower() == '.svg' and not single:
        raise ValueError('--output muss für Verzeichnisse/mehrere Eingaben ein Verzeichnis sein')
    for source in inputs:
        if source.is_dir():
            files = sorted(source.rglob('*') if recursive else source.iterdir())
            for path in files:
                if path.is_file() and path.suffix.lower() == '.png':
                    dest = output / path.relative_to(source) if output else path
                    jobs.append((path, dest.with_suffix('.svg')))
        elif source.is_file() and source.suffix.lower() == '.png':
            dest = (output if output.suffix.lower() == '.svg' else output / source.name) if output else source
            jobs.append((source, dest.with_suffix('.svg')))
        else:
            raise ValueError(f'PNG-Datei oder Verzeichnis nicht gefunden: {source}')
    seen = {}
    for source, dest in jobs:
        key = dest.resolve()
        if key in seen:
            raise ValueError(f'Ausgabekollision: {seen[key]} und {source} -> {dest}')
        seen[key] = source
        if source.resolve() == key:
            raise ValueError('Ausgabe darf keine Quelldatei ersetzen')
    return jobs


def parser():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.ArgumentDefaultsHelpFormatter)
    p.add_argument('inputs', type=Path, nargs='*', help='PNG-Dateien oder Verzeichnisse')
    p.add_argument('-r', '--recursive', action='store_true', help='Unterverzeichnisse verarbeiten')
    p.add_argument('-o', '--output', type=Path, help='Zielverzeichnis oder einzelne .svg-Datei')
    p.add_argument('--detail', choices=['low', 'balanced', 'high'], default='balanced', help='Detail-Vorgabe')
    p.add_argument('--accuracy', type=number(1, 8, True), default=8, help='Farbgenauigkeit: Bits je RGB-Kanal')
    p.add_argument('--colors', type=number(0, 256, True), default=0, help='Maximale Farbanzahl; 0 ohne feste Palette')
    p.add_argument('--smoothing', type=number(0, 10), help='Bézier-Vereinfachung in Pixeln; 0 für maximale Konturtreue')
    p.add_argument('--speckle', type=number(0, 1000, True), help='Kleine Farbflächen unter diesem Flächenwert entfernen')
    p.add_argument('--precision', type=number(0, 8, True), default=3, help='Nachkommastellen der Pfadkoordinaten')
    p.add_argument('--mode', choices=['color', 'mono'], default='color', help='Originalfarben oder Schwarzweiß')
    p.add_argument('--threshold', type=number(0, 255, True), default=128, help='Schwellwert im Schwarzweißmodus')
    p.add_argument('--max-pixels', type=number(1, 100_000_000, True), default=40_000_000, help='Maximale Pixelzahl pro PNG')
    p.add_argument('--overwrite', action='store_true', help='Vorhandene SVGs ersetzen; PNGs bleiben unverändert')
    p.add_argument('--validate', type=Path, nargs='+', metavar='SVG', help='Nur vorhandene SVGs validieren')
    return p


def main(argv=None):
    p = parser()
    args = p.parse_args(argv)
    if args.validate:
        if args.inputs or args.output:
            p.error('--validate darf nicht mit Eingaben/--output kombiniert werden')
        failed = 0
        for path in args.validate:
            try:
                stats = validate_svg(path)
                print(f'VALID {path}: {stats}')
            except (OSError, ValueError, ET.ParseError) as exc:
                failed += 1
                print(f'FEHLER {path}: {exc}', file=sys.stderr)
        return int(failed > 0)
    if not args.inputs:
        p.error('Mindestens eine PNG-Datei oder ein Verzeichnis angeben')
    try:
        jobs = plan(args.inputs, args.output, args.recursive)
        if not jobs:
            raise ValueError('Keine PNG-Dateien gefunden')
        dependencies()
    except (OSError, ValueError, RuntimeError) as exc:
        p.error(str(exc))
    failed = written = skipped = 0
    for source, dest in jobs:
        try:
            if dest.exists() and not args.overwrite:
                skipped += 1
                print(f'SKIP {dest} (existiert bereits)')
                continue
            data = convert(source, args)
            stats = validate_svg(data)
            write_atomic(dest, data, args.overwrite)
            written += 1
            print(f'OK {source} -> {dest}: {stats["paths"]} Pfade, {stats["commands"]} Pfadbefehle')
        except (OSError, ValueError, RuntimeError, ET.ParseError) as exc:
            failed += 1
            print(f'FEHLER {source}: {exc}', file=sys.stderr)
    print(f'{written} konvertiert, {skipped} übersprungen, {failed} Fehler')
    return int(failed > 0)


if __name__ == '__main__':
    sys.exit(main())
