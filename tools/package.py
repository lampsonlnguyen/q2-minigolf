#!/usr/bin/env python3
"""Package a verified Q2 ELF and original app icons; no IPG resources included."""
import argparse
import pathlib
import struct
import zipfile


def main():
    p = argparse.ArgumentParser()
    p.add_argument('binary', type=pathlib.Path)
    p.add_argument('output', type=pathlib.Path)
    a = p.parse_args()
    b = a.binary.read_bytes()
    if (len(b) < 52 or b[:7] != b'\x7fELF\x01\x01\x01' or
            struct.unpack_from('<H', b, 18)[0] != 8 or
            struct.unpack_from('<H', b, 16)[0] not in (2, 3)):
        p.error('expected executable ELF32 little-endian MIPS')
    flags = struct.unpack_from('<I', b, 36)[0]
    if flags & 0xf0000000 != 0x70000000 or not flags & 0x400:
        p.error('expected MIPS32r2 and NaN2008 ELF flags')
    root = pathlib.Path(__file__).resolve().parent.parent
    a.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(a.output, 'w', zipfile.ZIP_DEFLATED) as z:
        info = zipfile.ZipInfo('.mini-golf/q2-mini-golf')
        info.create_system = 3
        info.external_attr = 0o100755 << 16
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, b)
        for name in ('q2app', 'icon.png', 'icon-40.png', 'pane.png'):
            z.write(root / name, '.mini-golf/' + name)
    print(a.output)


if __name__ == '__main__':
    main()
