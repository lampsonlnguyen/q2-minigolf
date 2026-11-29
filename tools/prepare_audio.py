#!/usr/bin/env python3
"""Decode locally owned imported audio to streamed S16LE stereo PCM (44.1 kHz)."""
import argparse
import pathlib
import shutil
import subprocess
import tempfile


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('assets', type=pathlib.Path)
    a = p.parse_args()
    ffmpeg = shutil.which('ffmpeg')
    if not ffmpeg:
        p.error('ffmpeg is required on the host, not the Q2')
    sources = [f'{k}{c}.m4a' for k in 'ma' for c in range(3)]
    sources += [f'c{c:02d}bank/{i}.wav' for c in range(3) for i in range(10)]
    for name in sources:
        if not (a.assets / name).is_file():
            p.error(f'missing imported audio: {name}')
    for name in sources:
        target = (a.assets / 'audio' / name).with_suffix('.pcm')
        target.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(dir=target.parent, delete=False) as f:
            tmp = pathlib.Path(f.name)
        try:
            subprocess.run([ffmpeg, '-nostdin', '-v', 'error', '-y', '-i',
                            str(a.assets / name), '-map', '0:a:0', '-ac', '2',
                            '-ar', '44100', '-f', 's16le', str(tmp)], check=True)
            size = tmp.stat().st_size
            if not size or size % 4 or size > 64 * 1024 * 1024:
                raise ValueError(f'invalid decoded PCM length: {name}')
            tmp.replace(target)
        finally:
            tmp.unlink(missing_ok=True)
    print(f'Prepared {len(sources)} original audio streams')


if __name__ == '__main__':
    main()
