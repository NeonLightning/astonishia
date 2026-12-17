"""Validate the root profile or an unpacked RecompLauncher release."""
import argparse
import json
from pathlib import Path

import jsonschema

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('schema', type=Path)
parser.add_argument('folder', type=Path, nargs='?', default=Path('.'))
parser.add_argument('--data', type=Path)
args = parser.parse_args()
profile = json.loads((args.folder/'recomplauncher.json').read_text())
jsonschema.validate(profile, json.loads(args.schema.read_text()))
expected = json.loads(Path('recomplauncher.json').read_text())
if (args.folder/'AppRun').is_file():
    for key in ('start', 'prepare'):
        expected[key]['program'] = ['Astonishia-Story-Linux-x86_64.AppImage']
if profile != expected:
    raise SystemExit('Packaged profile differs from the project profile')
if args.folder != Path('.'):
    for phase in ('start', 'prepare'):
        if not any((args.folder / ('AppRun' if name.endswith('.AppImage') else name)).is_file()
                   for name in profile[phase]['program']):
            raise SystemExit(f'Missing {phase} program')
if args.data:
    for name in profile['prepare']['done']:
        path = args.data / name.removeprefix('{data}/')
        if not path.is_file() or path.stat().st_size == 0:
            raise SystemExit(f'Missing output {path}')
    for name in profile['saves']:
        if not name.startswith('{data}/.support/game/'):
            raise SystemExit(f'Unexpected save directory {name}')
print('Profile OK', args.folder)
