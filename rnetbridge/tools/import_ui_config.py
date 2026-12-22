#!/usr/bin/env python3
"""Import the existing, enrollment-matched Qt configuration cache for firmware."""
import argparse
import hashlib
import json
from pathlib import Path


def fingerprint(profile):
    canonical = json.dumps(profile, sort_keys=True, separators=(',', ':'), ensure_ascii=False)
    return hashlib.sha256(canonical.encode()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', type=Path, default=Path(__file__).resolve().parents[1] / 'private/enrollment.json')
    parser.add_argument('--cache', type=Path, help='Existing Qt labels.json, including its fingerprint')
    parser.add_argument('--output', type=Path, default=Path(__file__).resolve().parents[1] / 'private/ui-config.json')
    args = parser.parse_args()
    digest = fingerprint(json.loads(args.profile.read_text()))
    source = args.cache or Path.home() / '.local/share/LocalRNet/qt_attendant/configuration' / digest / 'labels.json'
    cached = json.loads(source.read_text())
    if cached.get('fingerprint') != digest or not isinstance(cached.get('labels'), dict):
        parser.error('Configuration cache does not match the enrollment profile')
    output = {'enrollment_fingerprint': digest, 'labels': cached['labels']}
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open('w') as stream:
        args.output.chmod(0o600)
        json.dump(output, stream, ensure_ascii=False)
    print('Imported enrollment-matched UI configuration')


if __name__ == '__main__':
    main()
