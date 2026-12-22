#!/usr/bin/env python3
"""Compile the existing private Linux enrollment profile for the ESP32 core."""
import argparse
import hashlib
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    profile = json.loads(args.profile.read_text())

    def octets(text, count):
        data = bytes.fromhex(text)
        if len(data) != count or len(text) != count * 2:
            raise ValueError('Invalid profile byte string')
        return data

    def array(data):
        return '{' + ','.join(str(b) for b in data) + '}'

    identity = octets(profile['identity'], 8)
    keys = octets(profile['announcement_keys'], 8)
    identities = [octets(value, 8) for value in profile['identities']]
    words = profile['other_high_words']
    if len(identities) != 5 or identities[0] != identity or len(set(identities)) != 5:
        raise ValueError('Invalid registered identity set')
    if len(words) != 4 or len(set(words)) != 4 or any(type(w) is not int or not 0 <= w <= 65535 for w in words):
        raise ValueError('Invalid arbitration word set')
    previous = -1
    records = []
    stages = {}
    entries = profile['startup_tables']
    if not 1 <= len(entries) <= 512:
        raise ValueError('Invalid startup table count')
    for entry in entries:
        identifier, milliseconds = int(entry['id'], 16), entry['ms']
        data = octets(entry['data'], 8)
        slot = (identifier >> 16) & 15
        if identifier & 0xfff00000 != 0x1ec00000 or slot > 4:
            raise ValueError('Invalid startup table identifier')
        if type(milliseconds) is not int or not previous <= milliseconds <= 20000:
            raise ValueError('Invalid startup table timestamp')
        previous = milliseconds
        if identifier & 0xffff == 0xf060 and data != identities[slot]:
            raise ValueError('Startup table identity differs')
        if identifier == 0x1ec0f062 and data != keys:
            raise ValueError('Startup table network keys differ')
        stages.setdefault(identifier & 0xffe0, set()).add(slot == 0)
        records.append('{{0x%x,8,true,false,%s},%d}' % (identifier, array(data), milliseconds))
    if any(roles != {True, False} for roles in stages.values()):
        raise ValueError('Every table stage requires own and peer records')
    reference = profile.get('resume_reference', {})
    configuration = [octets(value, 4) for value in reference.get('configuration', ['00000000'] * 2)]
    if len(configuration) != 2:
        raise ValueError('Invalid resume configuration')
    flags = octets(reference.get('flags', '00000000'), 4)
    profiles = octets(reference.get('profiles', '00000000'), 4)
    if reference and profiles != b'\x80\0\0\0':
        raise ValueError('Expected registered attendant profile 8')
    output = '''#pragma once
#include "../core/registration.hpp"
namespace rnetbridge {
inline const EnrollmentProfile enrollment_profile{
'''
    output += array(identity) + ',\n' + array(keys) + ',\n'
    output += '{{' + ','.join(array(i) for i in identities) + '}},\n'
    output += array(words) + ',\n{' + ',\n'.join(records) + '},\n'
    output += ('true' if reference else 'false') + ',' + ('true' if reference.get('verify_jsm_registration') else 'false') + ',\n'
    output += '{{' + ','.join(array(v) for v in configuration) + '}},\n' + array(flags) + ',' + array(profiles) + '\n};\n}\n'
    ui_file = args.profile.parent / 'ui-config.json'
    ui = {}
    if ui_file.exists():
        cached = json.loads(ui_file.read_text())
        canonical = json.dumps(profile, sort_keys=True, separators=(',', ':'), ensure_ascii=False)
        digest = hashlib.sha256(canonical.encode()).hexdigest()
        if cached.get('enrollment_fingerprint') != digest:
            raise ValueError('UI configuration does not match the enrollment profile; import it again')
        ui = cached.get('labels')
    if not isinstance(ui, dict):
        raise ValueError('UI configuration must be an object')
    ui_json = json.dumps(ui, ensure_ascii=True, separators=(',', ':'))
    if len(ui_json) > 32768:
        raise ValueError('UI configuration exceeds 32 KiB')
    output += '\nnamespace rnetbridge { inline constexpr char ui_configuration_json[] = ' + json.dumps(ui_json) + '; }\n'
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.output.exists() or args.output.read_text() != output:
        args.output.write_text(output)
    args.output.chmod(0o600)
    print(f'Validated {len(entries)} startup records in {len(stages)} stages')


if __name__ == '__main__':
    main()
