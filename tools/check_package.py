#!/usr/bin/env python3
"""Fail closed on malformed or unexpected Q2 card archives."""
import argparse
import pathlib
import struct
import zipfile

ROOT = ".minigolf/"
FILES = {"q2-minigolf", "q2app", "icon.png", "icon-40.png", "pane.png"}

def check(path):
    with zipfile.ZipFile(path) as z:
        assert len(z.namelist()) == len(FILES)
        assert set(z.namelist()) == {ROOT + n for n in FILES}
        assert z.testzip() is None
        app = z.getinfo(ROOT + "q2-minigolf")
        assert app.create_system == 3 and (app.external_attr >> 16) & 0o111
        b = z.read(app)
        assert len(b) >= 52 and b[:7] == b"\x7fELF\x01\x01\x01"
        etype, machine = struct.unpack_from("<HH", b, 16)
        assert etype == 2 and machine == 8
        flags = struct.unpack_from("<I", b, 36)[0]
        assert flags & 0xf0000000 == 0x70000000 and flags & 0x400
        phoff = struct.unpack_from("<I", b, 28)[0]
        phsize, phcount = struct.unpack_from("<HH", b, 42)
        assert phsize == 32 and 0 < phcount < 128
        assert phoff + phsize * phcount <= len(b)
        loaders = []
        for i in range(phcount):
            typ, off, _, _, size, _, perm, _ = struct.unpack_from("<8I", b, phoff + i * phsize)
            if typ == 3:
                assert off + size <= len(b)
                loaders.append(b[off:off+size])
            if typ == 0x6474e551:
                assert not perm & 1
        assert loaders == [b"/lib/ld-linux-mipsn8.so.1\0"], loaders
        manifest = dict(line.split("=", 1) for line in z.read(ROOT + "q2app").decode().splitlines())
        assert manifest == {"name": "Mini Golf", "game": "1", "audio": "2", "relocatable": "1"}
        for name, dim in (("icon.png", 52), ("icon-40.png", 40), ("pane.png", 96)):
            png = z.read(ROOT + name)
            assert png[:16] == b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR"
            assert struct.unpack_from(">II", png, 16) == (dim, dim)
    print("Verified Q2 Mini Golf package:", path)

if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("zip", type=pathlib.Path)
    check(p.parse_args().zip)
