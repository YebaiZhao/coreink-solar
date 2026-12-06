#!/usr/bin/env python3
"""Offline 1-bit bitmap extractor for ZLabs Pixel 12px (unitsPerEm=1200)."""
import argparse
import os
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_FONT = ROOT / ".local" / "fonts" / "ZLabsPixel_12px_M_CN.ttf"
DEFAULT_SOURCE = ROOT / "src"
DEFAULT_OUT = ROOT / "src" / "cn_font.hpp"


class TrueTypeFont:
    def __init__(self, path: Path) -> None:
        self.data = path.read_bytes()
        ntables = struct.unpack(">H", self.data[4:6])[0]
        self.tables = {}
        for i in range(ntables):
            tag = self.data[12 + i * 16 : 16 + i * 16].decode("ascii")
            off, ln = struct.unpack(">II", self.data[20 + i * 16 : 28 + i * 16])
            self.tables[tag] = (off, ln)

        head_off, _ = self.tables["head"]
        self.units_per_em = struct.unpack(">H", self.data[head_off + 18 : head_off + 20])[0]
        self.index_to_loc_format = struct.unpack(">h", self.data[head_off + 50 : head_off + 52])[0]
        hhea_off, _ = self.tables["hhea"]
        self.ascender = struct.unpack(">h", self.data[hhea_off + 4 : hhea_off + 6])[0]
        self.num_h_metrics = struct.unpack(">H", self.data[hhea_off + 34 : hhea_off + 36])[0]
        self.cmap = self._parse_cmap()

    def _parse_cmap(self) -> dict:
        cmap_off, _ = self.tables["cmap"]
        nsub = struct.unpack(">H", self.data[cmap_off + 2 : cmap_off + 4])[0]
        cmap4 = {}
        for i in range(nsub):
            suboff = struct.unpack(">I", self.data[cmap_off + 8 + i * 8 : cmap_off + 12 + i * 8])[0]
            so = cmap_off + suboff
            fmt = struct.unpack(">H", self.data[so : so + 2])[0]
            if fmt == 12:
                ng = struct.unpack(">I", self.data[so + 12 : so + 16])[0]
                cmap12 = {}
                for g in range(ng):
                    sc, ec, sg = struct.unpack(">III", self.data[so + 16 + g * 12 : so + 28 + g * 12])
                    for c in range(sc, ec + 1):
                        cmap12[c] = sg + (c - sc)
                return cmap12
            if fmt == 4 and not cmap4:
                seg_count = struct.unpack(">H", self.data[so + 6 : so + 8])[0] // 2
                ends = struct.unpack(f">{seg_count}H", self.data[so + 14 : so + 14 + seg_count * 2])
                starts = struct.unpack(
                    f">{seg_count}H", self.data[so + 16 + seg_count * 2 : so + 16 + seg_count * 4]
                )
                deltas = struct.unpack(
                    f">{seg_count}h", self.data[so + 16 + seg_count * 4 : so + 16 + seg_count * 6]
                )
                roff_base = so + 16 + seg_count * 6
                roffs = struct.unpack(f">{seg_count}H", self.data[roff_base : roff_base + seg_count * 2])
                for s in range(seg_count):
                    if starts[s] == 0xFFFF:
                        break
                    for c in range(starts[s], ends[s] + 1):
                        if roffs[s] == 0:
                            gid = (c + deltas[s]) & 0xFFFF
                        else:
                            addr = roff_base + s * 2 + roffs[s] + (c - starts[s]) * 2
                            gid = struct.unpack(">H", self.data[addr : addr + 2])[0]
                            if gid:
                                gid = (gid + deltas[s]) & 0xFFFF
                        if gid:
                            cmap4[c] = gid
        return cmap4

    def advance_width(self, gid: int) -> int:
        hmtx_off, _ = self.tables["hmtx"]
        idx = min(gid, self.num_h_metrics - 1)
        return struct.unpack(">H", self.data[hmtx_off + idx * 4 : hmtx_off + idx * 4 + 2])[0]

    def contours(self, gid: int) -> list:
        loca_off, _ = self.tables["loca"]
        glyf_off, _ = self.tables["glyf"]
        if self.index_to_loc_format == 0:
            o0, o1 = struct.unpack(">HH", self.data[loca_off + gid * 2 : loca_off + gid * 2 + 4])
            o0 *= 2
            o1 *= 2
        else:
            o0, o1 = struct.unpack(">II", self.data[loca_off + gid * 4 : loca_off + gid * 4 + 8])
        if o0 == o1:
            return []
        p = glyf_off + o0
        nc = struct.unpack(">h", self.data[p : p + 2])[0]
        p += 10
        if nc < 0:
            out = []
            while True:
                flags, comp_gid = struct.unpack(">HH", self.data[p : p + 4])
                p += 4
                if flags & 0x0001:
                    arg1, arg2 = struct.unpack(">hh" if (flags & 0x0002) else ">BB", self.data[p : p + 4])
                    p += 4
                else:
                    arg1, arg2 = struct.unpack(">bb" if (flags & 0x0002) else ">BB", self.data[p : p + 2])
                    p += 2
                a = d = 1.0
                b = c = 0.0
                if flags & 0x0008:
                    s = struct.unpack(">h", self.data[p : p + 2])[0] / 16384.0
                    a = d = s
                    p += 2
                elif flags & 0x0040:
                    a, d = [v / 16384.0 for v in struct.unpack(">hh", self.data[p : p + 4])]
                    p += 4
                elif flags & 0x0080:
                    a, b, c, d = [v / 16384.0 for v in struct.unpack(">hhhh", self.data[p : p + 8])]
                    p += 8
                dx = arg1 if (flags & 0x0002) else 0
                dy = arg2 if (flags & 0x0002) else 0
                for cont in self.contours(comp_gid):
                    out.append([(x * a + y * c + dx, x * b + y * d + dy) for x, y in cont])
                if not (flags & 0x0020):
                    break
            return out

        ends = struct.unpack(f">{nc}H", self.data[p : p + nc * 2])
        p += nc * 2
        ilen = struct.unpack(">H", self.data[p : p + 2])[0]
        p += 2 + ilen
        npts = ends[-1] + 1
        flags = []
        while len(flags) < npts:
            fl = self.data[p]
            p += 1
            flags.append(fl)
            if fl & 8:
                rep = self.data[p]
                p += 1
                flags.extend([fl] * rep)
        xs, x = [], 0
        for fl in flags:
            if fl & 2:
                dx = self.data[p]
                p += 1
                x += dx if (fl & 16) else -dx
            elif not (fl & 16):
                x += struct.unpack(">h", self.data[p : p + 2])[0]
                p += 2
            xs.append(x)
        ys, y = [], 0
        for fl in flags:
            if fl & 4:
                dy = self.data[p]
                p += 1
                y += dy if (fl & 32) else -dy
            elif not (fl & 32):
                y += struct.unpack(">h", self.data[p : p + 2])[0]
                p += 2
            ys.append(y)
        out = []
        start = 0
        for end in ends:
            out.append([(xs[k], ys[k]) for k in range(start, end + 1)])
            start = end + 1
        return out

    def rasterize_12px(self, cp: int) -> tuple:
        if cp not in self.cmap:
            raise KeyError(f"Missing glyph in font cmap: U+{cp:04X} ({chr(cp)!r})")
        gid = self.cmap[cp]
        unit_per_px = self.units_per_em / 12.0
        width = max(1, min(16, round(self.advance_width(gid) / unit_per_px)))
        cs = self.contours(gid)
        rows = []
        for py in range(12):
            sy = self.ascender - (py + 0.5) * unit_per_px
            mask = 0
            for px in range(width):
                sx = (px + 0.5) * unit_per_px
                inside = False
                for cont in cs:
                    n = len(cont)
                    for i in range(n):
                        x1, y1 = cont[i]
                        x2, y2 = cont[(i + 1) % n]
                        if (y1 > sy) != (y2 > sy):
                            xint = x1 + (sy - y1) * (x2 - x1) / (y2 - y1)
                            if sx < xint:
                                inside = not inside
                if inside:
                    mask |= 0x8000 >> px
            rows.append(mask)
        return width, rows


def collect_codepoints(source_path: Path) -> list:
    cps = set(range(0x20, 0x7F))
    cps.update((0x00B0, 0x00B1, 0x00B7))  # degree, plus-minus, middle dot
    paths = (
        [
            p
            for p in sorted(source_path.glob("*.hpp"))
            if p.name not in ("cn_font.hpp", "moon_map.hpp")
        ]
        if source_path.is_dir()
        else [source_path]
    )
    for path in paths:
        for ch in path.read_text(encoding="utf-8"):
            code = ord(ch)
            if code >= 0x80:
                cps.add(code)
    return sorted(cps)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--font", type=Path, default=Path(os.environ.get("COREINK_CN_FONT", DEFAULT_FONT)))
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT)
    args = parser.parse_args()

    if not args.font.exists():
        raise SystemExit(f"Font file not found: {args.font}")

    ttf = TrueTypeFont(args.font)
    cps = collect_codepoints(args.source)
    glyphs = [(cp, *ttf.rasterize_12px(cp)) for cp in cps]

    lines = [
        "#pragma once",
        "#include <cstdint>",
        "",
        "// Auto-generated by scripts/bake_cn_font.py from ZLabs Pixel 12px (SIL OFL 1.1).",
        "namespace solar {",
        "",
        "struct CnGlyph {",
        "  uint32_t cp;",
        "  uint8_t width;",
        "  uint16_t rows[12];",
        "};",
        "",
        f"static constexpr CnGlyph kCnGlyphs[{len(glyphs)}] = {{",
    ]
    for cp, width, rows in glyphs:
        hex_rows = ", ".join(f"0x{r:04X}" for r in rows)
        lines.append(f"    {{0x{cp:04X}, {width}, {{{hex_rows}}}}},")
    lines.extend(
        [
            "};",
            "",
            "inline const CnGlyph* findCnGlyph(uint32_t cp) {",
            "  int lo = 0;",
            f"  int hi = {len(glyphs)} - 1;",
            "  while (lo <= hi) {",
            "    const int mid = lo + ((hi - lo) >> 1);",
            "    if (kCnGlyphs[mid].cp == cp) {",
            "      return &kCnGlyphs[mid];",
            "    }",
            "    if (kCnGlyphs[mid].cp < cp) {",
            "      lo = mid + 1;",
            "    } else {",
            "      hi = mid - 1;",
            "    }",
            "  }",
            "  return nullptr;",
            "}",
            "",
            "}  // namespace solar",
            "",
        ]
    )
    args.out.write_text("\n".join(lines), encoding="utf-8")
    print(f"Baked {len(glyphs)} glyphs into {args.out}")


if __name__ == "__main__":
    main()
