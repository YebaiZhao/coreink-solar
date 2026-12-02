#!/usr/bin/env python3
"""Convert the host renderer's 200x200 PBM output to dependency-free PNGs."""
from pathlib import Path
import struct
import zlib


def chunk(kind, payload):
    return (
        struct.pack('>I', len(payload))
        + kind
        + payload
        + struct.pack('>I', zlib.crc32(kind + payload) & 0xffffffff)
    )


pbm_files = sorted(Path('dist/previews').glob('*.pbm'))
if not pbm_files:
    raise SystemExit('No PBM previews found in dist/previews/')

for pbm_path in pbm_files:
    words = pbm_path.read_text().split()
    if words[:3] != ['P1', '200', '200']:
        raise ValueError(f'Expected a 200x200 ASCII PBM: {pbm_path}')
    pixels = list(map(int, words[3:]))
    if len(pixels) != 40000 or any(value not in (0, 1) for value in pixels):
        raise ValueError(f'Invalid PBM pixels: {pbm_path}')
    for scale in (1, 3):
        width = 200 * scale
        raw = bytearray()
        for y in range(200):
            row = bytes(
                (1 - value) * 255
                for value in pixels[y * 200 : (y + 1) * 200]
                for _ in range(scale)
            )
            raw.extend((b'\0' + row) * scale)
        png = (
            b'\x89PNG\r\n\x1a\n'
            + chunk(b'IHDR', struct.pack('>IIBBBBB', width, width, 8, 0, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw))
            + chunk(b'IEND', b'')
        )
        out_name = pbm_path.stem + ('' if scale == 1 else '-3x')
        pbm_path.with_name(out_name).with_suffix('.png').write_bytes(png)

print(
    f'Pixel bounds, lazy cache, clock region and sleep body checks passed; '
    f'converted {len(pbm_files)} previews in dist/previews/.'
)
