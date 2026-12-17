from pathlib import Path
import re,sys
root=Path(sys.argv[1]).resolve()
if (root/'Build.exe').is_file():
    for name in ('Astonishia Launcher.exe', '.support/sdk/bin/g++.exe', '.support/bin/psprism.exe', '.support/bin/pspdecrypt.exe', '.support/lib/runtime.a'):
        if not (root/name).is_file(): raise SystemExit(name)
else:
    assert (root/'.support/scripts/setup.cmake').is_file()
bad=re.compile(r'(?i)(?:^|/)(?:\.git|original|disc|generated|ms0|states|logs|setup\.tmp|obj|PSP_GAME|\.support/game)(?:/|$)|(?:^|/)(?:guest_image[.]bin|relocations[.]bin|eboot[.]bin|param\.sfo|asto\.dat|astonishia(?:\.exe)?$|rengoku(?:\.exe)?$|native_unity_|func_[a-f0-9]{8}|shard_[a-f0-9]{4}|dispatch\.cpp|launcher\.ini)|\.(?:iso|cso|pbp|rgs|prx|log)$')
count=0
for p in root.rglob('*'):
    rel=p.relative_to(root).as_posix()
    if bad.search(rel): raise SystemExit(rel)
    if p.is_symlink() and (p.readlink().is_absolute() or not p.resolve(strict=True).is_relative_to(root)): raise SystemExit(rel)
    if p.is_file(): count+=1
print(root,count,'files checked')
