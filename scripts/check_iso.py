"""Fingerprint raw disc bytes. A hypothetical padded match is still a mismatch."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import zlib


def digest(crc, md5, sha1, extra=b''):
    md5, sha1 = md5.copy(), sha1.copy()
    md5.update(extra)
    sha1.update(extra)
    return dict(crc32=f'{zlib.crc32(extra, crc):08x}', md5=md5.hexdigest(),
                sha1=sha1.hexdigest())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('iso', type=Path)
    parser.add_argument('--size', type=int)
    for key in ('crc32', 'md5', 'sha1'):
        parser.add_argument('--' + key)
    args = parser.parse_args()
    expected = {}
    for key, length in [('crc32', 8), ('md5', 32), ('sha1', 40)]:
        value = getattr(args, key)
        if value is not None:
            if len(value) != length or not re.fullmatch('[0-9a-fA-F]+', value):
                parser.error(f'{key} requires {length} hexadecimal digits')
            expected[key] = value.lower()
    if args.size is not None and args.size <= 0:
        parser.error('size must be positive')
    if not args.iso.is_file():
        parser.error('provide a regular file')
    size = crc = 0
    md5 = hashlib.md5(usedforsecurity=False)
    sha1 = hashlib.sha1(usedforsecurity=False)
    try:
        with args.iso.open('rb') as disc:
            for chunk in iter(lambda: disc.read(1024 * 1024), b''):
                size += len(chunk)
                crc = zlib.crc32(chunk, crc)
                md5.update(chunk)
                sha1.update(chunk)
    except OSError as error:
        parser.error(str(error))
    if not size:
        parser.error('empty input')
    actual = digest(crc, md5, sha1)
    mismatch = [key for key, value in expected.items() if actual[key] != value]
    if args.size is not None and size != args.size:
        mismatch.append('size')
    result = dict(size=size, **actual, mismatches=mismatch)
    result['status'] = 'mismatch' if mismatch else ('match' if expected else 'unverified')
    if expected and args.size == size + 2048:
        padded = digest(crc, md5, sha1, bytes(2048))
        result['would_match_with_one_zero_sector'] = all(
            padded[key] == value for key, value in expected.items())
    print(json.dumps(result, indent=2))
    return int(bool(mismatch))


if __name__ == '__main__':
    raise SystemExit(main())

