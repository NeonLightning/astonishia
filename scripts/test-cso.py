"""Round-trip a user-supplied ISO through CSO v1 with mixed plain and compressed sectors."""
from array import array
from pathlib import Path
import hashlib
import shutil
import struct
import subprocess
import tempfile
import sys
import tomllib
import zlib

source = Path(sys.argv[1])
unpack = Path(__file__).resolve().parents[1] / "build/linux/.support/bin/unpack-cso"
size = source.stat().st_size
block = 2048
assert size == 115539968
project = Path(__file__).resolve().parents[1] / "game/project.toml"
expected = tomllib.loads(project.read_text())["input_sha256"]
with source.open("rb") as original:
    assert hashlib.file_digest(original, "sha256").hexdigest() == expected
with tempfile.TemporaryDirectory() as temp:
    target = Path(temp) / "US test.CSO"
    result = Path(temp) / "disc.iso"
    with source.open('rb') as disc, target.open('xb') as out:
        out.write(struct.pack('<4sI Q I BBH', b'CISO', 24, size, block, 1, 2, 0))
        index = array('I')
        out.seek(24 + 4 * (size // block + 1))
        while data := disc.read(block):
            packed = zlib.compress(data, level=1, wbits=-15)
            plain = len(packed) >= block or len(index) % 100 == 0
            index.append((out.tell() >> 2) | (int(plain) << 31))
            out.write(data if plain else packed)
            out.write(bytes(-out.tell() % 4))
        index.append(out.tell() >> 2)
        if sys.byteorder != 'little':
            index.byteswap()
        out.seek(24)
        index.tofile(out)

    command = [unpack, target, result]
    subprocess.run(command, check=True)
    with result.open("rb") as expanded:
        assert hashlib.file_digest(expanded, "sha256").hexdigest() == expected
    result.unlink()

    with target.open("r+b") as f:
        header = f.read(28)
        first = struct.unpack_from("<I", header, 24)[0]
        assert first & 0x80000000
        pos = (first & 0x7fffffff) << 2
        f.seek(pos)
        byte = f.read(1)[0]
        f.seek(pos)
        f.write(bytes([byte ^ 1]))
    subprocess.run(command, check=True)
    with result.open("rb") as expanded:
        assert hashlib.file_digest(expanded, "sha256").hexdigest() != expected
    result.unlink()
    # An unexpected acceptance must never touch the real installation.
    builder = Path(temp) / "scripts/build-game.sh"
    builder.parent.mkdir()
    (Path(temp) / "bin").mkdir()
    shutil.copy2(unpack.parents[1] / "scripts/build-game.sh", builder)
    shutil.copy2(unpack, Path(temp) / "bin")
    assert subprocess.run([builder, target]).returncode == 3

    assert not list(Path(temp).glob(".cso-*"))
    for offset, invalid in [(24, bytes(4)), (20, bytes([2])), (0, b"ZISO"),
                            (8, bytes(8)), (16, bytes(4)), (21, bytes([63]))]:
        with target.open("r+b") as f:
            f.write(header)
            f.seek(offset)
            f.write(invalid)
        assert subprocess.run(command).returncode == 3
        assert not result.exists()
    target.write_bytes(header)
    assert subprocess.run(command).returncode == 3
    assert not result.exists()
    print("CSO round trip, disc verification and invalid image checks passed")
