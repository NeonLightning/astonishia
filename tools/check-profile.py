"""Validate the root profile or an unpacked RecompLauncher release."""
import argparse
import json
import tomllib
from pathlib import Path

import jsonschema

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('schema', type=Path)
parser.add_argument('folder', type=Path, nargs='?', default=Path('.'))
parser.add_argument('--data', type=Path)
args = parser.parse_args()
profile = json.loads((args.folder/'recomplauncher.json').read_text())
jsonschema.validate(profile, json.loads(args.schema.read_text()))
if profile.get("repo") != "NeonLightning/astonishia" or profile.get("format") != 1:
    raise SystemExit("Unexpected repository or profile format")
if profile.get("saves") != ["{data}/.support/game/ms0", "{data}/.support/game/states"]:
    raise SystemExit("Save backup paths or order changed")
expected = json.loads(Path('recomplauncher.json').read_text())
disc = expected["inputs"][0]
if disc["formats"] != [{"type": "file", "extensions": ["iso", "cso"]}] or "check" in disc or "sha256" in disc:
    raise SystemExit("Both ISO and CSO must reach the builder for verification")
size = str(disc["dumps"][0]["size"])
digest = tomllib.loads(Path("game/project.toml").read_text())["input_sha256"]
for filename in ("scripts/build-game.sh", "tools/release/setup.cmake", "tools/release/Build.cpp"):
    source = Path(filename).read_text()
    if digest not in source or size not in source:
        raise SystemExit(f"Disc verification constants differ in {filename}")
if size not in Path("launcher/tools/cso.hpp").read_text():
    raise SystemExit("CSO expanded size differs from disc record")
if (args.folder/'AppRun').is_file():
    for key in ('start', 'prepare'):
        expected[key]['program'] = ['Astonishia-Story-Linux-x86_64.AppImage']
if profile != expected:
    raise SystemExit('Packaged profile differs from the project profile')
if args.folder.resolve() != Path.cwd().resolve():
    if (args.folder / "Build.exe").is_file():
        required = "Build.exe"
    elif (args.folder / "AppRun").is_file():
        required = "Astonishia-Story-Linux-x86_64.AppImage"
    else:
        required = "Astonishia Launcher"
    for phase in ("start", "prepare"):
        if required not in profile[phase]["program"]:
            raise SystemExit(f"Missing {required} in {phase}")
    program = args.folder / ("AppRun" if required.endswith(".AppImage") else required)
    if not program.is_file():
        raise SystemExit(f"Missing program {program}")
if args.data:
    for name in profile['prepare']['done']:
        path = args.data / name.removeprefix('{data}/')
        if not path.is_file() or path.stat().st_size == 0:
            raise SystemExit(f'Missing output {path}')
    for name in profile['saves']:
        if not name.startswith('{data}/.support/game/'):
            raise SystemExit(f'Unexpected save directory {name}')
print('Profile OK', args.folder)
