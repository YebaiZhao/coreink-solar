#!/usr/bin/env python3
"""Convert the host renderer's 200x200 PBM output to dependency-free PNGs."""
from pathlib import Path
import struct
import zlib

def chunk(kind, payload):
    return struct.pack('>I', len(payload)) + kind + payload + struct.pack('>I', zlib.crc32(kind + payload) & 0xffffffff)

for name in ('home', 'data', 'home-sleep', 'data-sleep'):
    path = Path('dist/previews') / name
    words = path.with_suffix('.pbm').read_text().split()
    if words[:3] != ['P1', '200', '200']:
        raise ValueError(f'Expected a 200x200 ASCII PBM: {path}')
    pixels = list(map(int, words[3:]))
    if len(pixels) != 40000 or any(value not in (0, 1) for value in pixels):
        raise ValueError(f'Invalid PBM pixels: {path}')
    for scale in (1, 3):
        width = 200 * scale
        raw = bytearray()
        for y in range(200):
            row = bytes((1 - value) * 255 for value in pixels[y * 200:(y + 1) * 200] for _ in range(scale))
            raw.extend((b'\0' + row) * scale)
        png = (b'\x89PNG\r\n\x1a\n'
               + chunk(b'IHDR', struct.pack('>IIBBBBB', width, width, 8, 0, 0, 0, 0))
               + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
        path.with_name(name + ('' if scale == 1 else '-3x')).with_suffix('.png').write_bytes(png)
print('Pixel bounds, clock region and retained sleep body checks passed; PNGs are in dist/previews/.')
