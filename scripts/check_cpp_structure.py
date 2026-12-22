#!/usr/bin/env python3
"""Audit class compilation boundaries using the generated Doxygen XML index."""
from __future__ import annotations

import argparse
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

LOCAL_RECORDS = {
    ('src/configuration_labels.cpp', 'IcsAxis'),
    ('qt_attendant/SeatView.cpp', 'Vector'),
    ('qt_attendant/tools/seat3d_preview.cpp', 'Frame'),
    ('qt_attendant/tools/seat3d_layers.cpp', 'Task'),
}


def main() -> int:
    """Check independent classes, their filenames and out-of-line method locations."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument('--xml', type=Path, default=Path('build/doxygen/xml'))
    parser.add_argument('--warnings', type=Path, default=Path('build/doxygen/warnings.log'))
    args = parser.parse_args()
    root = args.root.resolve()
    xml = args.xml if args.xml.is_absolute() else root / args.xml
    warnings = args.warnings if args.warnings.is_absolute() else root / args.warnings
    errors: list[str] = []
    if not (xml / 'index.xml').is_file():
        parser.error('Generate Doxygen XML before running this check.')
    if not warnings.is_file():
        errors.append('Doxygen warning log is missing.')
    elif warnings.read_text().strip():
        errors.append('Doxygen warnings remain; inspect ' + str(warnings))
    index = ET.parse(xml / 'index.xml').getroot()
    canonical_ids: dict[str, set[str]] = {}
    for entry in index.findall('compound'):
        if entry.get('kind') == 'file':
            definition = ET.parse(xml / (entry.get('refid') + '.xml')).find('compounddef')
            if definition is not None:
                where = definition.find('location')
                if where is not None:
                    canonical_ids[where.get('file', '')] = {
                        item.get('refid') for item in definition.findall('innerclass')}

    compounds = []
    for entry in index.findall('compound'):
        # Doxygen emits extra compounds for C++ using-declaration aliases.
        if entry.get('kind') not in ('class', 'struct', 'union'):
            continue
        definition = ET.parse(xml / (entry.get('refid') + '.xml')).find('compounddef')
        if definition is not None:
            where = definition.find('location')
            if where is not None and entry.get('refid') in canonical_ids.get(where.get('file', ''), set()):
                compounds.append(definition)
    names = {node.findtext('compoundname', '') for node in compounds}
    files: dict[Path, list[str]] = {}
    count = methods = 0
    for node in compounds:
        full = node.findtext('compoundname', '')
        name = full.rsplit('::', 1)[-1].split('<', 1)[0].strip()
        location = node.find('location')
        if location is None or not location.get('file') or not location.get('bodyfile'):
            continue
        path = Path(location.get('file'))
        path = path.resolve() if path.is_absolute() else (root / path).resolve()
        try:
            relative = path.relative_to(root).as_posix()
        except ValueError:
            continue  # Standard-library and Qt declarations are not project classes.
        if (relative, name) in LOCAL_RECORDS:
            continue
        # Nested records belong to the owning class's interface.
        prefixes = full.split('::')
        if any('::'.join(prefixes[:i]) in names for i in range(1, len(prefixes))):
            continue
        count += 1
        files.setdefault(path, []).append(full)
        if path.suffix != '.h' or path.stem != name:
            errors.append(f'{full}: expected {name}.h, found {relative}')
        implementation = path.with_suffix('.cpp')
        if not implementation.is_file():
            errors.append(f'{full}: missing {implementation.relative_to(root)}')
        if path.is_file() and '#pragma once' not in path.read_text():
            errors.append(f'{relative}: missing multiple-inclusion guard')
        for member in node.findall('./sectiondef/memberdef'):
            if member.get('kind') != 'function':
                continue
            place = member.find('location')
            if place is None or not place.get('bodyfile'):
                continue  # Pure virtual, Qt signal, inherited or generated member.
            methods += 1
            body = Path(place.get('bodyfile'))
            body = body.resolve() if body.is_absolute() else (root / body).resolve()
            if body == implementation:
                continue
            template = member.find('templateparamlist') is not None
            constant = member.get('constexpr') == 'yes' or member.get('consteval') == 'yes'
            if body == path and (template or constant):
                continue
            errors.append(f'{full}::{member.findtext("name")}: implementation in '
                          f'{body.relative_to(root)} instead of {implementation.relative_to(root)}')
    for path, contained in files.items():
        if len(contained) != 1:
            errors.append(f'{path.relative_to(root)}: independent classes share a header: {contained}')
    if errors:
        print('\n'.join(errors), file=sys.stderr)
        return 1
    print(f'C++ structure: {count} independent classes/records, {methods} method locations; '
          'Doxygen warning log clean.')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
