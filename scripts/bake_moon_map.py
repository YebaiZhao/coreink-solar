#!/usr/bin/env python3
"""Bake NASA LRO albedo & elevation BMPs into an offline 112x112 C++ header."""
from pathlib import Path
import math
import struct
import zlib

MAP_SIZE = 112
CENTER = (MAP_SIZE - 1) / 2.0  # 55.5


def load_bmp_luma(path: Path):
    data = path.read_bytes()
    if data[:2] != b"BM":
        raise ValueError(f"Not a BMP file: {path}")
    offset = struct.unpack_from("<I", data, 10)[0]
    w, h, _planes, bpp, comp = struct.unpack_from("<iiHHI", data, 18)
    if comp != 0 or bpp not in (24, 32):
        raise ValueError(f"Unsupported BMP format in {path}: bpp={bpp}, comp={comp}")
    top_down = h < 0
    height = abs(h)
    bytes_per_px = bpp // 8
    stride = (w * bytes_per_px + 3) & ~3
    rows = [[0.0] * w for _ in range(height)]
    for row_idx in range(height):
        src_row = row_idx if top_down else (height - 1 - row_idx)
        base = offset + src_row * stride
        out = rows[row_idx]
        for x in range(w):
            p = base + x * bytes_per_px
            b, g, r = data[p], data[p + 1], data[p + 2]
            out[x] = (0.299 * r + 0.587 * g + 0.114 * b) / 255.0
    return w, height, rows


def sample_bilinear(w: int, h: int, rows, u: float, v: float) -> float:
    x = max(0.0, min(w - 1.000001, u * (w - 1)))
    y = max(0.0, min(h - 1.000001, v * (h - 1)))
    x0 = int(x)
    y0 = int(y)
    x1 = min(w - 1, x0 + 1)
    y1 = min(h - 1, y0 + 1)
    fx = x - x0
    fy = y - y0
    r0 = rows[y0]
    r1 = rows[y1]
    top = r0[x0] * (1.0 - fx) + r0[x1] * fx
    bot = r1[x0] * (1.0 - fx) + r1[x1] * fx
    return top * (1.0 - fy) + bot * fy


def write_gray_png(path: Path, size: int, grid) -> None:
    def chunk(kind: bytes, payload: bytes) -> bytes:
        return (
            struct.pack(">I", len(payload))
            + kind
            + payload
            + struct.pack(">I", zlib.crc32(kind + payload) & 0xFFFFFFFF)
        )

    raw = bytearray()
    for y in range(size):
        raw.append(0)
        raw.extend(bytes(max(0, min(255, int(round(grid[y][x])))) for x in range(size)))
    png = (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 0, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(bytes(raw)))
        + chunk(b"IEND", b"")
    )
    path.write_bytes(png)


def main():
    root = Path(__file__).resolve().parent.parent
    lroc_path = root / ".local/assets/lroc.bmp"
    ldem_path = root / ".local/assets/ldem.bmp"
    if not lroc_path.exists() or not ldem_path.exists():
        raise SystemExit("Missing .local/assets/lroc.bmp or ldem.bmp")

    aw, ah, albedo_src = load_bmp_luma(lroc_path)
    dw, dh, dem_src = load_bmp_luma(ldem_path)
    print(f"Loaded LROC {aw}x{ah}, LDEM {dw}x{dh}")

    albedo_proj = [[0.0] * MAP_SIZE for _ in range(MAP_SIZE)]
    dem_proj = [[0.0] * MAP_SIZE for _ in range(MAP_SIZE)]
    r2_grid = [[0.0] * MAP_SIZE for _ in range(MAP_SIZE)]

    for iy in range(MAP_SIZE):
        for ix in range(MAP_SIZE):
            x = (ix - CENTER) / CENTER
            y = (iy - CENTER) / CENTER
            r2 = x * x + y * y
            r2_grid[iy][ix] = r2
            if r2 > 1.0:
                s = 1.0 / math.sqrt(r2)
                x *= s
                y *= s
            z = math.sqrt(max(0.0, 1.0 - x * x - y * y))
            lon = math.atan2(x, z)
            lat = math.asin(max(-1.0, min(1.0, -y)))
            u = 0.5 + lon / (2.0 * math.pi)
            v = 0.5 - lat / math.pi
            albedo_proj[iy][ix] = sample_bilinear(aw, ah, albedo_src, u, v)
            dem_proj[iy][ix] = sample_bilinear(dw, dh, dem_src, u, v)

    # Stretch albedo using 2nd..98th percentile inside the lunar disc, then sharpen gently.
    disc_vals = sorted(
        albedo_proj[iy][ix]
        for iy in range(MAP_SIZE)
        for ix in range(MAP_SIZE)
        if r2_grid[iy][ix] <= 1.0
    )
    p_lo = disc_vals[int(len(disc_vals) * 0.02)]
    p_hi = disc_vals[int(len(disc_vals) * 0.98)]
    span = max(1e-6, p_hi - p_lo)

    norm_albedo = [[0.0] * MAP_SIZE for _ in range(MAP_SIZE)]
    for iy in range(MAP_SIZE):
        for ix in range(MAP_SIZE):
            v = max(0.0, min(1.0, (albedo_proj[iy][ix] - p_lo) / span))
            norm_albedo[iy][ix] = v ** 0.90

    albedo_u8 = [[0] * MAP_SIZE for _ in range(MAP_SIZE)]
    for iy in range(MAP_SIZE):
        for ix in range(MAP_SIZE):
            total = 0.0
            count = 0
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    yy = max(0, min(MAP_SIZE - 1, iy + dy))
                    xx = max(0, min(MAP_SIZE - 1, ix + dx))
                    total += norm_albedo[yy][xx]
                    count += 1
            blur = total / count
            sharp = norm_albedo[iy][ix] + 0.45 * (norm_albedo[iy][ix] - blur)
            albedo_u8[iy][ix] = max(0, min(255, int(round(sharp * 255.0))))

    # Compute DEM central-difference slopes inside the disc.
    gx_raw = [[0.0] * MAP_SIZE for _ in range(MAP_SIZE)]
    gy_raw = [[0.0] * MAP_SIZE for _ in range(MAP_SIZE)]
    mags = []
    for iy in range(1, MAP_SIZE - 1):
        for ix in range(1, MAP_SIZE - 1):
            if r2_grid[iy][ix] > 0.94:
                continue
            gx = dem_proj[iy][ix + 1] - dem_proj[iy][ix - 1]
            gy = dem_proj[iy + 1][ix] - dem_proj[iy - 1][ix]
            gx_raw[iy][ix] = gx
            gy_raw[iy][ix] = gy
            mags.append(math.hypot(gx, gy))
    mags.sort()
    g_scale = mags[int(len(mags) * 0.985)] if mags else 1.0
    g_scale = max(1e-6, g_scale)

    slope_u8 = [[0x77] * MAP_SIZE for _ in range(MAP_SIZE)]
    for iy in range(MAP_SIZE):
        for ix in range(MAP_SIZE):
            if r2_grid[iy][ix] > 0.94:
                continue
            qx = max(-7, min(7, int(round((-gx_raw[iy][ix] / g_scale) * 7.0))))
            qy = max(-7, min(7, int(round((-gy_raw[iy][ix] / g_scale) * 7.0))))
            slope_u8[iy][ix] = ((qx + 7) << 4) | (qy + 7)

    # Write debug visual verification PNGs in .local/assets/
    write_gray_png(root / ".local/assets/baked_albedo.png", MAP_SIZE, albedo_u8)
    relief_vis = [
        [
            128 + (((slope_u8[y][x] >> 4) - 7) * 16)
            for x in range(MAP_SIZE)
        ]
        for y in range(MAP_SIZE)
    ]
    write_gray_png(root / ".local/assets/baked_relief.png", MAP_SIZE, relief_vis)

    def format_array(name: str, grid) -> str:
        lines = [f"constexpr uint8_t {name}[kMoonMapSize * kMoonMapSize] = {{"]
        flat = [grid[y][x] for y in range(MAP_SIZE) for x in range(MAP_SIZE)]
        for i in range(0, len(flat), 16):
            chunk_str = ",".join(f"0x{v:02x}" for v in flat[i : i + 16])
            lines.append(f"    {chunk_str},")
        lines.append("};")
        return "\n".join(lines)

    out_path = root / "src/moon_map.hpp"
    header = (
        "#pragma once\n"
        "#include <cstdint>\n\n"
        "// Baked from NASA SVS CGI Moon Kit (ID 4720, Public Domain)\n"
        "// Generated by scripts/bake_moon_map.py\n"
        "namespace solar {\n"
        f"constexpr int kMoonMapSize = {MAP_SIZE};\n\n"
        + format_array("kMoonAlbedo", albedo_u8)
        + "\n\n"
        + format_array("kMoonSlope", slope_u8)
        + "\n}  // namespace solar\n"
    )
    out_path.write_text(header, encoding="utf-8")
    print(f"Wrote {out_path} ({MAP_SIZE}x{MAP_SIZE} = {MAP_SIZE * MAP_SIZE} bytes x 2)")


if __name__ == "__main__":
    main()
