#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "cn_font.hpp"
#include "ephemeris.hpp"
#include "moon_map.hpp"

namespace solar {

constexpr int kBlack = 0;
constexpr int kWhite = 0xffff;

inline const char* pageTitle(int page, uint8_t lang = LANG_EN) {
  if (lang == LANG_ZH) {
    switch (page) {
      case PAGE_SOLAR_DIAL:
        return "太阳系";
      case PAGE_SKY:
        return "天象";
      case PAGE_PLANET_TABLE:
        return "行星表";
      case PAGE_MERCURY:
        return "水星";
      case PAGE_VENUS:
        return "金星";
      case PAGE_EARTH_MOON:
        return "月球";
      case PAGE_MARS:
        return "火星";
      case PAGE_JUPITER:
        return "木星";
      case PAGE_SATURN:
        return "土星";
      case PAGE_URANUS:
        return "天王星";
      case PAGE_NEPTUNE:
        return "海王星";
      case PAGE_SYSTEM:
        return "系统";
      default:
        return "太阳系";
    }
  }
  switch (page) {
    case PAGE_SOLAR_DIAL:
      return "SOLAR";
    case PAGE_SKY:
      return "SKY";
    case PAGE_PLANET_TABLE:
      return "PLANETS";
    case PAGE_MERCURY:
      return "MERCURY";
    case PAGE_VENUS:
      return "VENUS";
    case PAGE_EARTH_MOON:
      return "MOON";
    case PAGE_MARS:
      return "MARS";
    case PAGE_JUPITER:
      return "JUPITER";
    case PAGE_SATURN:
      return "SATURN";
    case PAGE_URANUS:
      return "URANUS";
    case PAGE_NEPTUNE:
      return "NEPTUNE";
    case PAGE_SYSTEM:
      return "SYSTEM";
    default:
      return "SOLAR";
  }
}

inline uint32_t nextUtf8(const char*& p) {
  const uint8_t c = static_cast<uint8_t>(*p);
  if (c == 0) {
    return 0;
  }
  ++p;
  if (c < 0x80) {
    return c;
  }
  if ((c & 0xE0) == 0xC0 && p[0]) {
    const uint32_t b1 = static_cast<uint8_t>(*p++);
    return ((c & 0x1Fu) << 6) | (b1 & 0x3Fu);
  }
  if ((c & 0xF0) == 0xE0 && p[0] && p[1]) {
    const uint32_t b1 = static_cast<uint8_t>(*p++);
    const uint32_t b2 = static_cast<uint8_t>(*p++);
    return ((c & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
  }
  if ((c & 0xF8) == 0xF0 && p[0] && p[1] && p[2]) {
    const uint32_t b1 = static_cast<uint8_t>(*p++);
    const uint32_t b2 = static_cast<uint8_t>(*p++);
    const uint32_t b3 = static_cast<uint8_t>(*p++);
    return ((c & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) | ((b2 & 0x3Fu) << 6) |
           (b3 & 0x3Fu);
  }
  return '?';
}

inline int measureZhWidth(const char* s, int scale = 1) {
  int w = 0;
  while (const uint32_t cp = nextUtf8(s)) {
    const CnGlyph* g = findCnGlyph(cp);
    w += (g ? g->width : 6) * scale;
  }
  return w;
}

template <class Display>
void drawZhText(Display& d, int x, int y, const char* s, int scale = 1,
                int fg = kBlack) {
  int cx = x;
  while (const uint32_t cp = nextUtf8(s)) {
    const CnGlyph* g = findCnGlyph(cp);
    if (!g) {
      cx += 6 * scale;
      continue;
    }
    for (int py = 0; py < 12; ++py) {
      const uint16_t row = g->rows[py];
      if (!row) {
        continue;
      }
      for (int px = 0; px < g->width; ++px) {
        if (row & (0x8000u >> px)) {
          if (scale == 1) {
            d.drawPixel(cx + px, y + py, fg);
          } else {
            d.fillRect(cx + px * scale, y + py * scale, scale, scale, fg);
          }
        }
      }
    }
    cx += g->width * scale;
  }
}

template <class Display>
void drawZhRight(Display& d, int rightEdge, int y, const char* s,
                 int scale = 1, int fg = kBlack) {
  drawZhText(d, rightEdge - measureZhWidth(s, scale), y, s, scale, fg);
}

struct Rect {
  int x, y, w, h;
};

inline bool intersects(const Rect& a, const Rect& b, int gap = 0) {
  return a.x < b.x + b.w + gap && a.x + a.w + gap > b.x &&
         a.y < b.y + b.h + gap && a.y + a.h + gap > b.y;
}

template <class Display>
void text(Display& d, int x, int y, const char* s) {
  d.setCursor(x, y);
  d.print(s);
}

template <class Display>
void textRight(Display& d, int rightEdge, int y, const char* s) {
  text(d, rightEdge - static_cast<int>(std::strlen(s)) * 6, y, s);
}

template <class Display>
void drawBatteryIcon(Display& d, int x, int y, int pct, bool charging) {
  d.drawRect(x, y, 16, 8, kBlack);
  d.fillRect(x + 16, y + 2, 2, 4, kBlack);
  if (charging) {
    d.drawLine(x + 9, y + 1, x + 6, y + 4, kBlack);
    d.drawLine(x + 6, y + 4, x + 9, y + 4, kBlack);
    d.drawLine(x + 9, y + 4, x + 6, y + 6, kBlack);
  } else {
    int fillW = (pct * 12 + 50) / 100;
    if (fillW < 0) {
      fillW = 0;
    }
    if (fillW > 12) {
      fillW = 12;
    }
    if (fillW > 0) {
      d.fillRect(x + 2, y + 2, fillW, 4, kBlack);
    }
  }
}

template <class Display>
void drawUpIcon(Display& d, int x, int y) {
  d.drawPixel(x + 2, y, kBlack);
  d.drawLine(x + 1, y + 1, x + 3, y + 1, kBlack);
  d.drawLine(x, y + 2, x + 4, y + 2, kBlack);
  d.drawLine(x, y + 3, x + 4, y + 3, kBlack);
}

template <class Display>
void drawDownIcon(Display& d, int x, int y) {
  d.drawLine(x, y + 1, x + 4, y + 1, kBlack);
  d.drawLine(x, y + 2, x + 4, y + 2, kBlack);
  d.drawLine(x + 1, y + 3, x + 3, y + 3, kBlack);
  d.drawPixel(x + 2, y + 4, kBlack);
}

template <class Display>
void drawDotIcon(Display& d, int x, int y) {
  d.drawRect(x, y, 5, 5, kBlack);
  d.fillRect(x + 1, y + 1, 3, 3, kBlack);
}

template <class Display>
void drawPowerIcon(Display& d, int x, int y) {
  d.drawPixel(x + 3, y, kBlack);
  d.drawPixel(x + 3, y + 1, kBlack);
  d.drawPixel(x + 3, y + 2, kBlack);
  d.drawPixel(x + 1, y + 1, kBlack);
  d.drawPixel(x + 5, y + 1, kBlack);
  d.drawLine(x, y + 2, x, y + 4, kBlack);
  d.drawLine(x + 6, y + 2, x + 6, y + 4, kBlack);
  d.drawPixel(x + 1, y + 5, kBlack);
  d.drawPixel(x + 5, y + 5, kBlack);
  d.drawLine(x + 2, y + 6, x + 4, y + 6, kBlack);
}

template <class Display>
void drawDottedCircle(Display& d, int cx, int cy, int r) {
  for (int deg = 0; deg < 360; deg += 10) {
    const double a = deg * rad;
    d.drawPixel(std::lround(cx + r * std::cos(a)), std::lround(cy - r * std::sin(a)), kBlack);
  }
}

template <class Display>
void drawDottedLine(Display& d, int x0, int y0, int x1, int y1) {
  const int steps = std::max(std::abs(x1 - x0), std::abs(y1 - y0));
  if (steps == 0) {
    d.drawPixel(x0, y0, kBlack);
    return;
  }
  for (int i = 0; i <= steps; i += 3) {
    const int px = x0 + ((x1 - x0) * i) / steps;
    const int py = y0 + ((y1 - y0) * i) / steps;
    d.drawPixel(px, py, kBlack);
  }
}

template <class Display>
void renderClock(Display& d, const Snapshot& s) {
  char line[8];
  std::snprintf(line, sizeof(line), "%02d:%02d", s.hour, s.minute);
  d.setTextSize(1);
  d.setTextColor(kBlack, kWhite);
  d.fillRect(165, 2, 32, 10, kWhite);
  text(d, 166, 3, line);
}

template <class Display>
void renderHeader(Display& d, const Snapshot& s, int page, bool sleeping,
                  bool showingHelp = false) {
  constexpr int rightEdge = 196;
  const bool zh = (s.lang == LANG_ZH);
  d.setTextColor(kBlack, kWhite);
  d.fillRect(0, 0, 200, 29, kWhite);

  const char* title = (showingHelp && page == PAGE_SOLAR_DIAL)
                          ? (zh ? "关于" : "ABOUT")
                          : pageTitle(page, s.lang);
  if (zh) {
    drawZhText(d, 4, 1, title, 2, kBlack);
  } else {
    d.setTextSize(2);
    text(d, 4, 6, title);
  }

  char pageStr[16];
  std::snprintf(pageStr, sizeof(pageStr), "%d/%d", page + 1, kPageCount);
  d.setTextSize(1);
  if (sleeping) {
    textRight(d, rightEdge, 3, pageStr);
  } else {
    textRight(d, 159, 3, pageStr);
    renderClock(d, s);
  }

  char line[16];
  std::snprintf(line, sizeof(line), "%04d-%02d-%02d", s.year, s.month, s.day);
  textRight(d, rightEdge, 17, line);
  d.drawLine(4, 28, 195, 28, kBlack);
}

template <class Display>
void renderFooter(Display& d, const Snapshot& s, int page, bool sleeping,
                  bool showingHelp = false) {
  const bool zh = (s.lang == LANG_ZH);
  d.setTextSize(1);
  d.setTextColor(kBlack, kWhite);
  d.fillRect(0, 184, 200, 16, kWhite);
  d.drawLine(4, 184, 195, 184, kBlack);

  if (sleeping) {
    if (zh) {
      d.fillRect(4, 184, 27, 16, kBlack);
      drawZhText(d, 6, 186, "休眠", 1, kWhite);
      drawPowerIcon(d, 38, 188);
      drawZhText(d, 47, 186, "按侧键唤醒", 1, kBlack);
    } else {
      d.fillRect(4, 184, 33, 16, kBlack);
      d.setTextColor(kWhite, kBlack);
      text(d, 6, 189, "SLEEP");
      d.setTextColor(kBlack, kWhite);
      drawPowerIcon(d, 41, 189);
      text(d, 50, 189, "PWR TO WAKE");
    }
  } else if (zh) {
    const char* midZh =
        (page == PAGE_SYSTEM)
            ? "语言"
            : (showingHelp ? "返回"
                           : ((page == PAGE_SOLAR_DIAL) ? "关于" : "说明"));
    drawZhText(d, 6, 186, "活跃", 1, kBlack);
    d.drawLine(30, 184, 30, 199, kBlack);
    drawPowerIcon(d, 38, 188);
    drawZhText(d, 47, 186, "休眠", 1, kBlack);
    drawUpIcon(d, 82, 189);
    drawDownIcon(d, 88, 189);
    drawZhText(d, 95, 186, "切换", 1, kBlack);
    drawDotIcon(d, 131, 189);
    drawZhText(d, 138, 186, midZh, 1, kBlack);
  } else {
    const char* midLabel =
        (page == PAGE_SYSTEM)
            ? "LANG"
            : (showingHelp ? "BACK"
                           : ((page == PAGE_SOLAR_DIAL) ? "ABOUT" : "INFO"));
    text(d, 6, 189, "AWAKE");
    d.drawLine(36, 184, 36, 199, kBlack);
    drawPowerIcon(d, 41, 189);
    text(d, 50, 189, "SLEEP");
    drawUpIcon(d, 85, 190);
    drawDownIcon(d, 91, 190);
    text(d, 98, 189, "PAGE");
    drawDotIcon(d, 129, 190);
    text(d, 136, 189, midLabel);
  }
  drawBatteryIcon(d, 178, zh ? 188 : 189, s.battery, s.charging);
}

inline const char* planetCharZh(int idx) {
  static constexpr const char* kChars[8] = {"水", "金", "地", "火",
                                            "木", "土", "天", "海"};
  return (idx >= 0 && idx < 8) ? kChars[idx] : "?";
}

inline const char* planetShortZh(int idx) {
  static constexpr const char* kShort[8] = {"水星", "金星", "地球", "火星",
                                            "木星", "土星", "天王", "海王"};
  return (idx >= 0 && idx < 8) ? kShort[idx] : "?";
}

template <class Display>
void renderSolarDialPage(Display& d, const AstroCache& c, uint8_t lang) {
  const bool zh = (lang == LANG_ZH);
  constexpr int cx = 100;
  constexpr int cy = 100;
  constexpr int radius = 53;
  d.drawCircle(cx, cy, radius, kBlack);
  for (int angle = 0; angle < 360; angle += 10) {
    const double a = angle * rad;
    const int end = radius + (angle % 30 == 0 ? 5 : 2);
    d.drawLine(
        std::lround(cx + radius * std::cos(a)),
        std::lround(cy - radius * std::sin(a)),
        std::lround(cx + end * std::cos(a)),
        std::lround(cy - end * std::sin(a)),
        kBlack);
  }
  text(d, 177, 96, "0");
  text(d, 94, 31, "90");
  text(d, 6, 96, "180");
  text(d, 91, 160, "270");

  const int boxW = zh ? 12 : 18;
  const int boxH = zh ? 12 : 8;
  int px[8], py[8];
  Rect labels[8];
  for (int n = 0; n < 8; ++n) {
    const double a = c.planets[n].longitude * rad;
    const int r = 8 + n * 6;
    px[n] = std::lround(cx + r * std::cos(a));
    py[n] = std::lround(cy - r * std::sin(a));
  }
  for (int n = 0; n < 8; ++n) {
    double best = 1e12;
    Rect chosen{px[n] - boxW / 2, py[n] - boxH / 2, boxW, boxH};
    for (int dx = -27; dx <= 18; dx += 3) {
      for (int dy = -20; dy <= 16; dy += 3) {
        Rect candidate{px[n] + dx, py[n] + dy, boxW, boxH};
        if (candidate.x < 24 || candidate.x + boxW > 175 ||
            candidate.y < 42 || candidate.y + boxH > 158) {
          continue;
        }
        double score = (dx + boxW / 2) * (dx + boxW / 2) +
                       (dy + boxH / 2) * (dy + boxH / 2);
        for (int k = 0; k < n; ++k) {
          if (intersects(candidate, labels[k], 2)) {
            score += 10000;
          }
        }
        for (int k = 0; k < 8; ++k) {
          const int r = k == 2 ? 5 : 3;
          if (intersects(candidate, {px[k] - r, py[k] - r, 2 * r + 1, 2 * r + 1}, 1)) {
            score += 10000;
          }
        }
        if (intersects(candidate, {cx - 4, cy - 4, 9, 9}, 1)) {
          score += 10000;
        }
        if (score < best) {
          best = score;
          chosen = candidate;
        }
      }
    }
    labels[n] = chosen;
  }
  for (int n = 0; n < 8; ++n) {
    d.drawLine(px[n], py[n], labels[n].x + boxW / 2, labels[n].y + boxH / 2, kBlack);
  }
  for (int n = 0; n < 8; ++n) {
    d.fillRect(labels[n].x - 1, labels[n].y - 1, boxW + 2, boxH + 2, kWhite);
    if (zh) {
      drawZhText(d, labels[n].x, labels[n].y, planetCharZh(n));
    } else {
      text(d, labels[n].x, labels[n].y, shortNames[n]);
    }
  }
  d.fillCircle(cx, cy, 2, kBlack);
  for (int n = 0; n < 8; ++n) {
    d.fillCircle(px[n], py[n], 2, kBlack);
    if (n == 2) {
      d.drawCircle(px[n], py[n], 4, kBlack);
    }
  }
  if (zh) {
    drawZhText(d, 4, 170, "J2000真经度 · 半径压缩");
  } else {
    text(d, 4, 174, "J2000 ANGLE TRUE; R SCALED");
  }
}

template <class Display>
void renderPlanetTablePage(Display& d, const AstroCache& c, uint8_t lang) {
  static constexpr const char* kNamesZh[8] = {
      "水星", "金星", "地球*", "火星", "木星", "土星", "天王星", "海王星"};
  char line[40];
  if (lang == LANG_ZH) {
    drawZhText(d, 6, 32, "序号");
    drawZhText(d, 36, 32, "天体");
    drawZhText(d, 96, 32, "日心黄经");
    drawZhRight(d, 194, 32, "日距(AU)");
    for (int n = 0; n < 8; ++n) {
      const int y = 47 + n * 15;
      std::snprintf(line, sizeof(line), "%d", n + 1);
      drawZhText(d, 9, y, line);
      drawZhText(d, 36, y, kNamesZh[n]);
      std::snprintf(line, sizeof(line), "%5.1f°", displayLongitude(c.planets[n].longitude));
      drawZhText(d, 102, y, line);
      std::snprintf(line, sizeof(line), "%6.3f", c.planets[n].distance);
      drawZhRight(d, 194, y, line);
    }
    drawZhText(d, 6, 169, "*地球采用地月质心近似");
    return;
  }
  text(d, 4, 33, "  BODY      LON     SUN/AU");
  for (int n = 0; n < 8; ++n) {
    std::snprintf(
        line, sizeof(line), "%d %-8s %5.1f  %6.3f",
        n + 1, names[n], displayLongitude(c.planets[n].longitude), c.planets[n].distance);
    text(d, 4, 48 + n * 15, line);
  }
  text(d, 4, 173, "*EARTH: EM BARYCENTER");
}

inline float clampf(float v, float lo, float hi) {
  return (v < lo) ? lo : ((v > hi) ? hi : v);
}

inline float smoothstepf(float edge0, float edge1, float x) {
  const float t = clampf((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

inline void sampleInnerPlanetSurface(int idx, float nx, float ny, float nz,
                                     float& albedo, float& sx, float& sy) {
  sx = 0.0f;
  sy = 0.0f;
  if (idx == 0) {
    // Mercury: cratered silicate crust, bright ejecta rims, and Caloris-like basin.
    struct Crater {
      float cx, cy, cr, depth;
    };
    static constexpr Crater kCraters[] = {
        {-0.28f, -0.18f, 0.30f, 0.42f},
        {0.34f, -0.26f, 0.20f, 0.36f},
        {0.16f, 0.32f, 0.24f, 0.38f},
        {-0.42f, 0.30f, 0.16f, 0.30f},
        {0.02f, -0.04f, 0.13f, 0.28f},
        {0.46f, 0.12f, 0.14f, 0.28f},
        {-0.10f, -0.52f, 0.15f, 0.28f},
        {-0.14f, 0.56f, 0.13f, 0.26f},
        {0.26f, -0.58f, 0.11f, 0.24f},
    };
    float baseAlb =
        0.72f + 0.13f * std::sin(3.4f * nx + 1.9f * ny) *
                    std::cos(2.9f * ny - 1.6f * nx);
    for (const auto& c : kCraters) {
      const float dx = nx - c.cx;
      const float dy = ny - c.cy;
      const float d = std::sqrt(dx * dx + dy * dy);
      if (d < c.cr * 1.25f) {
        const float u = d / c.cr;
        if (u < 0.85f) {
          const float bowl = (0.85f - u) / 0.85f;
          baseAlb -= 0.14f * bowl;
          if (d > 1e-4f) {
            const float slope = c.depth * (u / 0.85f);
            sx += slope * (dx / d);
            sy += slope * (dy / d);
          }
        } else {
          const float rim = 1.0f - std::abs(u - 0.96f) / 0.29f;
          if (rim > 0.0f) {
            baseAlb += 0.20f * rim;
            if (d > 1e-4f) {
              sx -= 0.24f * rim * (dx / d);
              sy -= 0.24f * rim * (dy / d);
            }
          }
        }
      }
    }
    albedo = clampf(baseAlb, 0.42f, 0.98f);
    return;
  }

  if (idx == 1) {
    // Venus: dense CO2 shroud with smooth UV chevron cloud bands.
    const float chev =
        0.60f * std::cos(9.0f * ny + 1.80f * std::cos(2.6f * nx) - 0.5f * nx) +
        0.40f * std::sin(5.2f * ny - 1.25f * std::abs(nx) + 0.4f);
    albedo = clampf(0.82f + 0.18f * chev, 0.52f, 1.0f);
    return;
  }

  // Mars: ~18 deg axis tilt, bright white North Polar Cap, and dark basaltic plains.
  const float u = nx * 0.951f - ny * 0.309f;
  const float v = nx * 0.309f + ny * 0.951f;
  const float capEdge = -0.70f + 0.045f * std::sin(5.0f * u);
  if (v < capEdge) {
    albedo = 1.0f;
    return;
  }
  struct DarkRegion {
    float cx, cy, rx, ry, weight;
  };
  static constexpr DarkRegion kMaria[] = {
      {0.18f, 0.06f, 0.25f, 0.35f, 0.56f},   // Syrtis Major wedge
      {-0.32f, -0.22f, 0.30f, 0.24f, 0.42f}, // Mare Acidalia
      {-0.18f, 0.32f, 0.42f, 0.22f, 0.44f},  // Equatorial dark belt
      {0.46f, 0.24f, 0.24f, 0.20f, 0.36f},   // Mare Tyrrhenum
  };
  float dust = 0.89f + 0.05f * std::sin(6.5f * u) * std::cos(5.5f * v);
  if (v < capEdge + 0.08f) {
    dust -= 0.18f;  // Dark circumpolar sand belt highlighting white cap
  }
  for (const auto& m : kMaria) {
    const float dx = (u - m.cx) / m.rx;
    const float dy = (v - m.cy) / m.ry;
    const float r2 = dx * dx + dy * dy;
    if (r2 < 1.4f) {
      dust -= m.weight * std::exp(-2.1f * r2);
    }
  }
  const float relief = 0.09f * std::cos(9.0f * u + 3.0f * v);
  sx = relief;
  sy = 0.06f * std::sin(8.0f * v - 2.0f * u);
  albedo = clampf(dust, 0.32f, 0.96f);
  (void)nz;
}

template <class Display>
void renderDetailedInnerPlanet(Display& d, int cx, int cy, int r, int idx,
                               double phaseAngleDeg, bool litRight) {
  const float phase = static_cast<float>(phaseAngleDeg * rad);
  const float sinPhase = std::sin(phase);
  float lx = (litRight ? 1.0f : -1.0f) * sinPhase;
  float ly = -0.10f * sinPhase;
  float lz = std::cos(phase);
  const float invL = 1.0f / std::sqrt(lx * lx + ly * ly + lz * lz);
  lx *= invL;
  ly *= invL;
  lz *= invL;

  const float invR = 1.0f / static_cast<float>(r);
  const int width = 2 * r + 1;
  const int r2Max = r * r;
  const float kBaseDark = (idx == 1) ? 0.04f : 0.06f;
  const float termLow = (idx == 1) ? -0.24f : ((idx == 3) ? -0.18f : -0.12f);
  const float termHigh = (idx == 1) ? 0.48f : ((idx == 3) ? 0.40f : 0.32f);
  const float slopeMix = (idx == 0) ? 0.38f : ((idx == 3) ? 0.20f : 0.0f);

  float errBuf[2][56]{};
  uint8_t rowBlack[56]{};
  float* errCur = errBuf[0];
  float* errNxt = errBuf[1];

  for (int row = 0; row < width; ++row) {
    const int dy = row - r;
    const int xSpan =
        static_cast<int>(std::sqrt(static_cast<float>(r2Max - dy * dy)));
    const int cMin = r - xSpan;
    const int cMax = r + xSpan;
    std::fill(errNxt, errNxt + width, 0.0f);

    const float ny = dy * invR;
    const float nyTerm = 1.0f - ny * ny;
    const float yLight = ny * ly;
    const int dir = (row & 1) ? -1 : 1;
    const int startCol = (dir > 0) ? cMin : cMax;
    const int endCol = (dir > 0) ? (cMax + 1) : (cMin - 1);

    for (int col = startCol; col != endCol; col += dir) {
      const float nx = (col - r) * invR;
      const float z2 = nyTerm - nx * nx;
      const float nz = (z2 > 0.0f) ? std::sqrt(z2) : 0.0f;
      const float ndotl0 = nx * lx + yLight + nz * lz;

      float albedo = 0.8f;
      float sx = 0.0f;
      float sy = 0.0f;
      sampleInnerPlanetSurface(idx, nx, ny, nz, albedo, sx, sy);

      const float px = nx + sx;
      const float py = ny + sy;
      const float invLen = 1.0f / std::sqrt(px * px + py * py + nz * nz);
      const float ndotl = (px * lx + py * ly + nz * lz) * invLen;

      const float eff = ndotl0 + slopeMix * (ndotl - ndotl0);
      const float softTerm = smoothstepf(termLow, termHigh, eff);

      const float ndPos = std::max(0.0f, ndotl0);
      float dayShade = 1.0f;
      if (idx == 1) {
        dayShade = 0.52f + 0.48f * std::pow(nz, 0.45f);
      } else {
        const float relief =
            clampf((ndotl + 0.16f) / (ndPos + 0.16f), 0.48f, 1.34f);
        const float limb = (idx == 3)
                               ? (0.74f + 0.26f * std::pow(nz, 0.30f))
                               : clampf(0.84f + 0.16f * ndPos /
                                                    (ndPos + 0.22f * nz + 0.05f),
                                        0.80f, 1.0f);
        dayShade = limb * relief;
      }

      const float dayTarget = clampf(albedo * dayShade, 0.0f, 1.0f);
      const float nightTarget = kBaseDark * (0.45f + 0.55f * albedo);
      const float target = nightTarget + (dayTarget - nightTarget) * softTerm;

      const float sample = clampf(target + errCur[col], 0.0f, 1.0f);
      const bool isWhite = sample >= 0.5f;
      const float err = sample - (isWhite ? 1.0f : 0.0f);
      rowBlack[col] = isWhite ? 0 : 1;

      const int cFwd = col + dir;
      const int cBack = col - dir;
      if (cFwd >= cMin && cFwd <= cMax) {
        errCur[cFwd] += err * (7.0f / 16.0f);
      }
      if (cBack >= 0 && cBack < width) {
        errNxt[cBack] += err * (3.0f / 16.0f);
      }
      errNxt[col] += err * (5.0f / 16.0f);
      if (cFwd >= 0 && cFwd < width) {
        errNxt[cFwd] += err * (1.0f / 16.0f);
      }
    }

    int col = cMin;
    while (col <= cMax) {
      if (!rowBlack[col]) {
        ++col;
        continue;
      }
      const int runStart = col;
      while (col <= cMax && rowBlack[col]) {
        ++col;
      }
      d.fillRect(cx - r + runStart, cy + dy, col - runStart, 1, kBlack);
    }

    std::swap(errCur, errNxt);
  }
  d.drawCircle(cx, cy, r, kBlack);
}

template <class Display>
void renderInnerPlanetPage(Display& d, const AstroCache& c, int idx, uint8_t lang) {
  const PlanetDetail& det = c.detail[idx];
  const Planet& p = c.planets[idx];
  const Planet& ear = c.planets[2];
  constexpr int cx = 50;
  constexpr int cy = 77;
  const double rEar = (idx == 3) ? 22.0 : 36.0;
  const double aPx = (idx == 0) ? 21.0 : ((idx == 1) ? 26.0 : 35.0);

  drawDottedCircle(d, cx, cy, static_cast<int>(rEar));

  const double e = p.eccentricity;
  const double bPx = aPx * std::sqrt(1.0 - e * e);
  const double periRad = base[idx][4] * rad;
  const double cosP = std::cos(periRad);
  const double sinP = std::sin(periRad);
  for (int deg = 0; deg < 360; deg += 4) {
    const double E = deg * rad;
    const double ox = aPx * (std::cos(E) - e);
    const double oy = bPx * std::sin(E);
    d.drawPixel(
        cx + std::lround(ox * cosP - oy * sinP),
        cy - std::lround(ox * sinP + oy * cosP),
        kBlack);
  }

  const int px = cx + std::lround((aPx / p.semiMajorAxis) * p.x);
  const int py = cy - std::lround((aPx / p.semiMajorAxis) * p.y);
  const int ex = cx + std::lround((rEar / ear.semiMajorAxis) * ear.x);
  const int ey = cy - std::lround((rEar / ear.semiMajorAxis) * ear.y);

  drawDottedLine(d, ex, ey, px, py);
  d.fillCircle(cx, cy, 2, kBlack);
  d.fillCircle(ex, ey, 2, kBlack);
  d.drawCircle(ex, ey, 4, kBlack);
  d.fillCircle(px, py, 3, kBlack);

  char line[32];
  if (lang == LANG_ZH) {
    std::snprintf(line, sizeof(line), "黄经 %5.1f°", displayLongitude(det.helioLon));
    drawZhText(d, 102, 33, line);
    std::snprintf(line, sizeof(line), "日距 %5.3fAU", det.helioDist);
    drawZhText(d, 102, 48, line);
    std::snprintf(line, sizeof(line), "地距 %5.3fAU", det.geoDist);
    drawZhText(d, 102, 63, line);
    std::snprintf(line, sizeof(line), "距角 %4.1f°%s", det.elongationDeg,
                  det.eveningStar ? "东" : "西");
    drawZhText(d, 102, 78, line);
    std::snprintf(line, sizeof(line), "照亮  %3d%%",
                  static_cast<int>(std::lround(det.illumination * 100.0)));
    drawZhText(d, 102, 93, line);
    std::snprintf(line, sizeof(line), "光时 %4.1fm", det.lightMinutes);
    drawZhText(d, 102, 108, line);

    drawDottedLine(d, 6, 126, 194, 126);
    renderDetailedInnerPlanet(d, 29, 155, 22, idx, det.phaseAngleDeg, det.eveningStar);

    std::snprintf(line, sizeof(line), "公转 %3d%%",
                  static_cast<int>(std::lround(det.orbitFrac * 100.0)));
    drawZhText(d, 58, 140, line);
    std::snprintf(line, sizeof(line), "%ld天/周", std::lround(det.periodDays));
    drawZhRight(d, 194, 140, line);

    std::snprintf(line, sizeof(line), "相角 %5.1f°", det.phaseAngleDeg);
    drawZhText(d, 58, 159, line);
    drawZhRight(d, 194, 159, det.eveningStar ? "傍晚昏星" : "清晨晨星");
    return;
  }

  std::snprintf(line, sizeof(line), "LON   %5.1fd", displayLongitude(det.helioLon));
  text(d, 102, 35, line);
  std::snprintf(line, sizeof(line), "SUN  %5.3fAU", det.helioDist);
  text(d, 102, 50, line);
  std::snprintf(line, sizeof(line), "GEO  %5.3fAU", det.geoDist);
  text(d, 102, 65, line);
  std::snprintf(line, sizeof(line), "ELONG %4.1f%c", det.elongationDeg, det.eveningStar ? 'E' : 'W');
  text(d, 102, 80, line);
  std::snprintf(line, sizeof(line), "ILLUM   %3d%%", static_cast<int>(std::lround(det.illumination * 100.0)));
  text(d, 102, 95, line);
  std::snprintf(line, sizeof(line), "LIGHT  %4.1fm", det.lightMinutes);
  text(d, 102, 110, line);

  drawDottedLine(d, 6, 126, 194, 126);
  renderDetailedInnerPlanet(d, 29, 155, 22, idx, det.phaseAngleDeg, det.eveningStar);

  std::snprintf(line, sizeof(line), "ORBIT  %3d%%", static_cast<int>(std::lround(det.orbitFrac * 100.0)));
  text(d, 58, 142, line);
  std::snprintf(line, sizeof(line), "%ldd YEAR", std::lround(det.periodDays));
  textRight(d, 194, 142, line);

  std::snprintf(line, sizeof(line), "PHASE %5.1fd", det.phaseAngleDeg);
  text(d, 58, 160, line);
  textRight(d, 194, 160, det.eveningStar ? "EVENING" : "MORNING");
}

inline const float* moonAlbedoLut() {
  static float lut[256];
  static bool ready = false;
  if (!ready) {
    for (int i = 0; i < 256; ++i) {
      lut[i] = 0.36f + 0.64f * std::pow(i / 255.0f, 0.58f);
    }
    ready = true;
  }
  return lut;
}

template <class Display>
void renderDetailedMoon(Display& d, int cx, int cy, int r, const MoonData& m) {
  constexpr float kBaseDark = 0.16f;
  constexpr float kTermLow = -0.20f;
  constexpr float kTermInvSpan = 1.0f / 0.58f;
  constexpr float kSlopeMix = 0.38f;

  const float* albedoLut = moonAlbedoLut();
  const float chi = static_cast<float>(m.brightLimbDeg * rad);
  const float phase = static_cast<float>(m.phaseAngleDeg * rad);
  const float sinPhase = std::sin(phase);
  const float lx = -std::sin(chi) * sinPhase;
  const float ly = -std::cos(chi) * sinPhase;
  const float lz = std::cos(phase);

  const float pRad = static_cast<float>(m.axisTiltDeg * rad);
  const float cosP = std::cos(pRad);
  const float sinP = std::sin(pRad);
  const float half = (kMoonMapSize - 1) * 0.5f;
  const float maxCoord = kMoonMapSize - 1.0001f;
  const float slopeScale = 0.55f / 7.0f;
  const float invR = 1.0f / static_cast<float>(r);
  const int width = 2 * r + 1;
  const int r2Max = r * r;

  float errBuf[2][108]{};
  uint8_t rowBlack[108]{};
  float* errCur = errBuf[0];
  float* errNxt = errBuf[1];

  for (int row = 0; row < width; ++row) {
    const int dy = row - r;
    const int xSpan = static_cast<int>(std::sqrt(static_cast<float>(r2Max - dy * dy)));
    const int cMin = r - xSpan;
    const int cMax = r + xSpan;
    std::fill(errNxt, errNxt + width, 0.0f);

    const float ny = dy * invR;
    const float nyTerm = 1.0f - ny * ny;
    const float yLight = ny * ly;
    const int dir = (row & 1) ? -1 : 1;
    const int startCol = (dir > 0) ? cMin : cMax;
    const int endCol = (dir > 0) ? (cMax + 1) : (cMin - 1);

    for (int col = startCol; col != endCol; col += dir) {
      const float nx = (col - r) * invR;
      const float z2 = nyTerm - nx * nx;
      const float nz = (z2 > 0.0f) ? std::sqrt(z2) : 0.0f;
      const float ndotl0 = nx * lx + yLight + nz * lz;

      const float u = nx * cosP - ny * sinP;
      const float v = nx * sinP + ny * cosP;
      const float fx = clampf((u + 1.0f) * half, 0.0f, maxCoord);
      const float fy = clampf((v + 1.0f) * half, 0.0f, maxCoord);
      const int ix0 = static_cast<int>(fx);
      const int iy0 = static_cast<int>(fy);
      const float wx = fx - ix0;
      const float wy = fy - iy0;

      const int idx00 = iy0 * kMoonMapSize + ix0;
      const float a00 = static_cast<float>(kMoonAlbedo[idx00]);
      const float a10 = static_cast<float>(kMoonAlbedo[idx00 + 1]);
      const float a01 = static_cast<float>(kMoonAlbedo[idx00 + kMoonMapSize]);
      const float a11 = static_cast<float>(kMoonAlbedo[idx00 + kMoonMapSize + 1]);
      const float aTop = a00 + (a10 - a00) * wx;
      const float aBot = a01 + (a11 - a01) * wx;
      const int albedoIdx = static_cast<int>(aTop + (aBot - aTop) * wy + 0.5f);

      const int ixN = static_cast<int>(fx + 0.5f);
      const int iyN = static_cast<int>(fy + 0.5f);
      const uint8_t packed = kMoonSlope[iyN * kMoonMapSize + ixN];
      const float gx = static_cast<float>((packed >> 4) - 7);
      const float gy = static_cast<float>((packed & 0x0f) - 7);
      const float sx = (gx * cosP + gy * sinP) * slopeScale;
      const float sy = (-gx * sinP + gy * cosP) * slopeScale;

      const float px = nx + sx;
      const float py = ny + sy;
      const float invLen = 1.0f / std::sqrt(px * px + py * py + nz * nz);
      const float ndotl = (px * lx + py * ly + nz * lz) * invLen;

      // Blend continuously across the terminator with Earthshine on the night side.
      const float eff = ndotl0 + kSlopeMix * (ndotl - ndotl0);
      const float t = clampf((eff - kTermLow) * kTermInvSpan, 0.0f, 1.0f);
      const float softTerm = t * t * (3.0f - 2.0f * t);

      const float ndPos = std::max(0.0f, ndotl0);
      const float reliefDay = clampf((ndotl + 0.15f) / (ndPos + 0.15f), 0.45f, 1.38f);
      const float dayShade =
          clampf(0.86f + 0.14f * ndPos / (ndPos + 0.25f * nz + 0.05f), 0.82f, 1.0f) * reliefDay;
      const float dayTarget = clampf(albedoLut[albedoIdx] * dayShade, 0.0f, 1.0f);
      const float nightTarget = kBaseDark * (0.55f + 0.45f * (albedoIdx / 255.0f));
      const float target = nightTarget + (dayTarget - nightTarget) * softTerm;

      const float sample = clampf(target + errCur[col], 0.0f, 1.0f);
      const bool isWhite = sample >= 0.5f;
      const float err = sample - (isWhite ? 1.0f : 0.0f);
      rowBlack[col] = isWhite ? 0 : 1;

      const int cFwd = col + dir;
      const int cBack = col - dir;
      if (cFwd >= cMin && cFwd <= cMax) {
        errCur[cFwd] += err * (7.0f / 16.0f);
      }
      if (cBack >= 0 && cBack < width) {
        errNxt[cBack] += err * (3.0f / 16.0f);
      }
      errNxt[col] += err * (5.0f / 16.0f);
      if (cFwd >= 0 && cFwd < width) {
        errNxt[cFwd] += err * (1.0f / 16.0f);
      }
    }

    int col = cMin;
    while (col <= cMax) {
      if (!rowBlack[col]) {
        ++col;
        continue;
      }
      const int runStart = col;
      while (col <= cMax && rowBlack[col]) {
        ++col;
      }
      d.fillRect(cx - r + runStart, cy + dy, col - runStart, 1, kBlack);
    }

    std::swap(errCur, errNxt);
  }
  d.drawCircle(cx, cy, r, kBlack);
}

inline const char* moonPhaseZh(const char* name) {
  if (!name) return "月相";
  if (std::strcmp(name, "NEW MOON") == 0) return "新月";
  if (std::strcmp(name, "WAX CRES") == 0) return "蛾眉月";
  if (std::strcmp(name, "FIRST QTR") == 0) return "上弦月";
  if (std::strcmp(name, "WAX GIBB") == 0) return "盈凸月";
  if (std::strcmp(name, "FULL MOON") == 0) return "满月";
  if (std::strcmp(name, "WAN GIBB") == 0) return "亏凸月";
  if (std::strcmp(name, "LAST QTR") == 0) return "下弦月";
  if (std::strcmp(name, "WAN CRES") == 0) return "残月";
  return name;
}

template <class Display>
void renderEarthMoonPage(Display& d, const AstroCache& c, uint8_t lang) {
  const MoonData& m = c.moon;
  renderDetailedMoon(d, 55, 107, 50, m);

  char line[32];
  if (lang == LANG_ZH) {
    drawZhText(d, 112, 37, moonPhaseZh(m.phaseName));
    std::snprintf(line, sizeof(line), "照亮  %3d%%",
                  static_cast<int>(std::lround(m.illumination * 100.0)));
    drawZhText(d, 112, 58, line);
    std::snprintf(line, sizeof(line), "月龄 %4.1f天", m.ageDays);
    drawZhText(d, 112, 78, line);
    std::snprintf(line, sizeof(line), "地距 %ldkm", std::lround(m.distanceKm));
    drawZhText(d, 112, 98, line);
    std::snprintf(line, sizeof(line), "视径 %4.1f'", m.angularDiamArcmin);
    drawZhText(d, 112, 118, line);
    std::snprintf(line, sizeof(line), "黄纬 %+5.1f°", m.eclipticLatDeg);
    drawZhText(d, 112, 138, line);
    std::snprintf(line, sizeof(line), "轴倾 %+5.1f°", m.axisTiltDeg);
    drawZhText(d, 112, 158, line);
    return;
  }

  text(d, 112, 40, m.phaseName);
  std::snprintf(line, sizeof(line), "ILLUM   %3d%%", static_cast<int>(std::lround(m.illumination * 100.0)));
  text(d, 112, 62, line);
  std::snprintf(line, sizeof(line), "AGE   %4.1fd", m.ageDays);
  text(d, 112, 82, line);
  std::snprintf(line, sizeof(line), "DIST %6ldkm", std::lround(m.distanceKm));
  text(d, 112, 102, line);
  std::snprintf(line, sizeof(line), "DIAM  %4.1f'", m.angularDiamArcmin);
  text(d, 112, 122, line);
  std::snprintf(line, sizeof(line), "LAT  %+5.1fd", m.eclipticLatDeg);
  text(d, 112, 142, line);
  std::snprintf(line, sizeof(line), "TILT %+5.1fd", m.axisTiltDeg);
  text(d, 112, 162, line);
}

template <class Display>
void renderGiantMetrics(Display& d, const PlanetDetail& det, bool lightInHours,
                        uint8_t lang) {
  char line[32];
  if (lang == LANG_ZH) {
    std::snprintf(line, sizeof(line), "黄经 %5.1f°", displayLongitude(det.helioLon));
    drawZhText(d, 6, 122, line);
    std::snprintf(line, sizeof(line), "日距 %5.2fAU", det.helioDist);
    drawZhText(d, 6, 142, line);
    std::snprintf(line, sizeof(line), "地距 %5.2fAU", det.geoDist);
    drawZhText(d, 6, 162, line);

    if (lightInHours) {
      std::snprintf(line, sizeof(line), "光时 %4.2fh", det.lightMinutes / 60.0);
    } else {
      std::snprintf(line, sizeof(line), "光时 %4.1fm", det.lightMinutes);
    }
    drawZhText(d, 104, 122, line);
    std::snprintf(line, sizeof(line), "距角 %4.1f°%s", det.elongationDeg,
                  det.eveningStar ? "东" : "西");
    drawZhText(d, 104, 142, line);
    std::snprintf(line, sizeof(line), "公转  %3d%%",
                  static_cast<int>(std::lround(det.orbitFrac * 100.0)));
    drawZhText(d, 104, 162, line);
    return;
  }

  std::snprintf(line, sizeof(line), "LON   %5.1fd", displayLongitude(det.helioLon));
  text(d, 6, 124, line);
  std::snprintf(line, sizeof(line), "SUN  %5.2fAU", det.helioDist);
  text(d, 6, 144, line);
  std::snprintf(line, sizeof(line), "GEO  %5.2fAU", det.geoDist);
  text(d, 6, 164, line);

  if (lightInHours) {
    std::snprintf(line, sizeof(line), "LIGHT  %4.2fh", det.lightMinutes / 60.0);
  } else {
    std::snprintf(line, sizeof(line), "LIGHT  %4.1fm", det.lightMinutes);
  }
  text(d, 104, 124, line);
  std::snprintf(line, sizeof(line), "ELONG %4.1f%c", det.elongationDeg, det.eveningStar ? 'E' : 'W');
  text(d, 104, 144, line);
  std::snprintf(line, sizeof(line), "ORBIT   %3d%%", static_cast<int>(std::lround(det.orbitFrac * 100.0)));
  text(d, 104, 164, line);
}

template <class Display>
void renderJupiterPage(Display& d, const AstroCache& c, uint8_t lang) {
  static constexpr const char* kJMoonsZh[4] = {"一", "二", "三", "四"};
  const bool zh = (lang == LANG_ZH);
  const PlanetDetail& det = c.detail[4];
  constexpr int cx = 100;
  constexpr int cy = 74;
  d.drawRect(6, 36, 188, 76, kBlack);
  drawDottedLine(d, 22, cy, 178, cy);
  if (zh) {
    drawZhText(d, 9, 68, "西");
    drawZhText(d, 180, 68, "东");
  } else {
    text(d, 10, 70, "W");
    text(d, 184, 70, "E");
  }

  int mx[4];
  Rect labels[4];
  for (int i = 0; i < 4; ++i) {
    const int rawX = cx + static_cast<int>(std::lround(det.jMoons[i].xRj * 2.8));
    mx[i] = std::max(24, std::min(176, rawX));
  }

  const int boxH = zh ? 12 : 8;
  const int candY[4] = {zh ? 40 : 42, 52, zh ? 88 : 90, zh ? 99 : 99};
  for (int i = 0; i < 4; ++i) {
    const int lx = std::max(10, std::min(178, mx[i] - 6));
    double best = 1e12;
    Rect chosen{lx, candY[0], 12, boxH};
    for (int row : candY) {
      const Rect cand{lx, row, 12, boxH};
      double score = std::abs(row - cy);
      if (intersects(cand, {88, 62, 24, 24}, 1)) {
        score += 10000;
      }
      for (int k = 0; k < i; ++k) {
        if (intersects(cand, labels[k], 2)) {
          score += 10000;
        }
      }
      if (score < best) {
        best = score;
        chosen = cand;
      }
    }
    labels[i] = chosen;
  }

  for (int i = 0; i < 4; ++i) {
    const int lineEndY = (labels[i].y < cy) ? (labels[i].y + boxH) : (labels[i].y - 1);
    d.drawLine(mx[i], cy, mx[i], lineEndY, kBlack);
  }
  for (int i = 0; i < 4; ++i) {
    d.fillRect(labels[i].x - 1, labels[i].y - 1, 14, boxH + 2, kWhite);
    if (zh) {
      drawZhText(d, labels[i].x, labels[i].y, kJMoonsZh[i]);
    } else {
      text(d, labels[i].x, labels[i].y, det.jMoons[i].code);
    }
  }

  d.fillCircle(cx, cy, 9, kWhite);
  d.drawCircle(cx, cy, 9, kBlack);
  d.drawLine(cx - 7, cy - 3, cx + 7, cy - 3, kBlack);
  d.drawLine(cx - 7, cy + 3, cx + 7, cy + 3, kBlack);

  for (int i = 0; i < 4; ++i) {
    if (det.jMoons[i].inFront) {
      d.fillCircle(mx[i], cy, 2, kBlack);
    } else {
      d.fillCircle(mx[i], cy, 2, kWhite);
      d.drawCircle(mx[i], cy, 2, kBlack);
    }
  }

  renderGiantMetrics(d, det, false, lang);
}

template <class Display>
void drawSaturnRingHalf(Display& d, int cx, int cy, int rx, int ry, bool front, bool positiveTilt, int color) {
  for (int deg = 0; deg < 360; deg += 2) {
    const double a = deg * rad;
    const double s = std::sin(a);
    const bool isFront = positiveTilt ? (s >= 0.0) : (s <= 0.0);
    if (isFront != front) {
      continue;
    }
    const int px = cx + std::lround(rx * std::cos(a));
    const int py = cy + std::lround(ry * s);
    d.drawPixel(px, py, color);
  }
}

template <class Display>
void renderSaturnPage(Display& d, const AstroCache& c, uint8_t lang) {
  const bool zh = (lang == LANG_ZH);
  const PlanetDetail& det = c.detail[5];
  constexpr int cx = 100;
  constexpr int cy = 74;
  d.drawRect(6, 36, 188, 76, kBlack);

  constexpr int rp = 13;
  constexpr int rxOut = 35;
  constexpr int rxIn = 20;
  const double sinB = std::sin(det.saturnRingTiltDeg * rad);
  const int ryOut = std::max(2, static_cast<int>(std::lround(rxOut * std::fabs(sinB))));
  const int ryIn = std::max(1, static_cast<int>(std::lround(rxIn * std::fabs(sinB))));
  const bool posTilt = det.saturnRingTiltDeg >= 0.0;

  drawSaturnRingHalf(d, cx, cy, rxOut, ryOut, false, posTilt, kBlack);
  drawSaturnRingHalf(d, cx, cy, rxOut - 1, ryOut, false, posTilt, kBlack);
  drawSaturnRingHalf(d, cx, cy, rxIn, ryIn, false, posTilt, kBlack);

  d.fillCircle(cx, cy, rp, kWhite);
  d.drawCircle(cx, cy, rp, kBlack);
  d.drawLine(cx - 10, cy - 4, cx + 10, cy - 4, kBlack);

  drawSaturnRingHalf(d, cx, cy, rxOut - 2, std::max(1, ryOut - 1), true, posTilt, kWhite);
  drawSaturnRingHalf(d, cx, cy, rxOut, ryOut, true, posTilt, kBlack);
  drawSaturnRingHalf(d, cx, cy, rxOut - 1, ryOut, true, posTilt, kBlack);
  drawSaturnRingHalf(d, cx, cy, rxIn, ryIn, true, posTilt, kBlack);

  const int tx = std::max(14, std::min(186, cx + static_cast<int>(std::lround(det.titanX * 68.0))));
  const int ty = std::max(42, std::min(102, cy + static_cast<int>(std::lround(det.titanY * 22.0))));
  if (det.titanInFront) {
    d.fillCircle(tx, ty, 2, kBlack);
  } else {
    d.fillCircle(tx, ty, 2, kWhite);
    d.drawCircle(tx, ty, 2, kBlack);
  }
  char line[24];
  if (zh) {
    int tiX = (tx < cx) ? (tx - 28) : (tx + 5);
    if (tiX < 10 || tiX + 24 > 190) {
      tiX = std::max(10, std::min(166, tx - 12));
    }
    int tiY = std::max(38, std::min(96, ty - 6));
    const Rect ringBox{cx - 38, cy - ryOut - 2, 76, 2 * ryOut + 5};
    if (intersects({tiX, tiY, 24, 12}, ringBox, 2)) {
      tiY = (ty <= cy) ? std::max(38, cy - ryOut - 15)
                       : std::min(96, cy + ryOut + 4);
    }
    d.fillRect(tiX - 1, tiY - 1, 26, 13, kWhite);
    drawZhText(d, tiX, tiY, "卫六");
    std::snprintf(line, sizeof(line), "倾角 %+.1f°", det.saturnRingTiltDeg);
    drawZhRight(d, 190, 39, line);
  } else {
    const int tiX = (tx + 17 <= 190) ? (tx + 5) : (tx - 16);
    text(d, tiX, std::max(40, std::min(96, ty - 4)), "TI");
    std::snprintf(line, sizeof(line), "B %+.1fd", det.saturnRingTiltDeg);
    textRight(d, 190, 40, line);
  }

  renderGiantMetrics(d, det, false, lang);
}

template <class Display>
void renderUranusPage(Display& d, const AstroCache& c, uint8_t lang) {
  const PlanetDetail& det = c.detail[6];
  constexpr int cx = 100;
  constexpr int cy = 74;
  constexpr double tilt = 7.8 * rad;
  const double cosT = std::cos(tilt);
  const double sinT = std::sin(tilt);

  d.drawRect(6, 36, 188, 76, kBlack);

  auto drawUranusRing = [&](bool front) {
    for (int deg = 0; deg < 360; deg += 3) {
      const double a = deg * rad;
      const double ca = std::cos(a);
      if ((ca >= 0.0) != front) {
        continue;
      }
      const double ox = 7.0 * ca;
      const double oy = 28.0 * std::sin(a);
      const int px = cx + std::lround(ox * cosT - oy * sinT);
      const int py = cy + std::lround(ox * sinT + oy * cosT);
      d.drawPixel(px, py, kBlack);
    }
  };

  d.drawLine(cx - 28, cy - 4, cx + 28, cy + 4, kBlack);
  drawUranusRing(false);
  d.fillCircle(cx, cy, 14, kWhite);
  d.drawCircle(cx, cy, 14, kBlack);
  drawUranusRing(true);

  renderGiantMetrics(d, det, true, lang);
}

template <class Display>
void renderNeptunePage(Display& d, const AstroCache& c, uint8_t lang) {
  const bool zh = (lang == LANG_ZH);
  const PlanetDetail& det = c.detail[7];
  constexpr int cx = 100;
  constexpr int cy = 74;
  d.drawRect(6, 36, 188, 76, kBlack);
  drawDottedLine(d, 22, cy, 178, cy);
  if (zh) {
    drawZhText(d, 9, 68, "西");
    drawZhText(d, 180, 68, "东");
  } else {
    text(d, 10, 70, "W");
    text(d, 184, 70, "E");
  }

  const int tx = std::max(24, std::min(176, cx + static_cast<int>(std::lround(det.tritonX * 62.0))));
  const int ty = std::max(44, std::min(102, cy + static_cast<int>(std::lround(det.tritonY * 22.0))));

  const int trW = zh ? 24 : 12;
  const int trH = zh ? 12 : 8;
  const int trX = std::max(10, std::min(190 - trW, tx - trW / 2));
  int trY = (ty <= cy) ? std::max(38, ty - trH - 3) : std::min(108 - trH, ty + 4);
  if (std::abs(tx - cx) <= 22 && trY > 52 && trY < 90) {
    trY = (ty <= cy) ? 40 : 94;
  }
  const int lineEndY = (trY < ty) ? (trY + trH) : (trY - 1);
  d.drawLine(tx, ty, tx, lineEndY, kBlack);
  d.fillRect(trX - 1, trY - 1, trW + 2, trH + 2, kWhite);
  if (zh) {
    drawZhText(d, trX, trY, "卫一");
  } else {
    text(d, trX, trY, "TR");
  }

  d.fillCircle(cx, cy, 10, kWhite);
  d.drawCircle(cx, cy, 10, kBlack);
  d.drawLine(cx - 8, cy - 2, cx + 8, cy - 2, kBlack);
  d.fillCircle(cx + 3, cy + 3, 1, kBlack);

  if (det.tritonInFront) {
    d.fillCircle(tx, ty, 2, kBlack);
  } else {
    d.fillCircle(tx, ty, 2, kWhite);
    d.drawCircle(tx, ty, 2, kBlack);
  }

  renderGiantMetrics(d, det, true, lang);
}

inline void formatUtcOffset(int tzOffsetMin, char* buf, size_t size) {
  const char sign = tzOffsetMin < 0 ? '-' : '+';
  const int absMin = tzOffsetMin < 0 ? -tzOffsetMin : tzOffsetMin;
  std::snprintf(buf, size, "%c%02d:%02d", sign, absMin / 60, absMin % 60);
}

template <class Display>
void drawTagIcon(Display& d, int x, int y) {
  d.drawRect(x + 1, y, 5, 7, kBlack);
  d.drawLine(x + 2, y + 2, x + 4, y + 2, kBlack);
  d.drawLine(x + 2, y + 4, x + 3, y + 4, kBlack);
}

template <class Display>
void drawChipIcon(Display& d, int x, int y) {
  d.drawRect(x + 1, y + 1, 5, 5, kBlack);
  d.drawPixel(x + 3, y + 3, kBlack);
  d.drawPixel(x + 2, y, kBlack);
  d.drawPixel(x + 4, y, kBlack);
  d.drawPixel(x + 2, y + 6, kBlack);
  d.drawPixel(x + 4, y + 6, kBlack);
  d.drawPixel(x, y + 2, kBlack);
  d.drawPixel(x, y + 4, kBlack);
  d.drawPixel(x + 6, y + 2, kBlack);
  d.drawPixel(x + 6, y + 4, kBlack);
}

template <class Display>
void drawScreenIcon(Display& d, int x, int y) {
  d.drawRect(x, y, 7, 5, kBlack);
  d.drawPixel(x + 3, y + 5, kBlack);
  d.drawLine(x + 1, y + 6, x + 5, y + 6, kBlack);
  d.drawPixel(x + 2, y + 2, kBlack);
  d.drawPixel(x + 4, y + 2, kBlack);
}

template <class Display>
void drawClockIcon(Display& d, int x, int y) {
  d.drawCircle(x + 3, y + 3, 3, kBlack);
  d.drawLine(x + 3, y + 1, x + 3, y + 3, kBlack);
  d.drawLine(x + 3, y + 3, x + 5, y + 3, kBlack);
}

template <class Display>
void drawMiniBatIcon(Display& d, int x, int y) {
  d.drawLine(x + 2, y, x + 4, y, kBlack);
  d.drawRect(x + 1, y + 1, 5, 6, kBlack);
  d.fillRect(x + 2, y + 4, 3, 2, kBlack);
}

template <class Display>
void drawBoltIcon(Display& d, int x, int y) {
  d.drawLine(x + 4, y, x + 1, y + 3, kBlack);
  d.drawLine(x + 1, y + 3, x + 5, y + 3, kBlack);
  d.drawLine(x + 5, y + 3, x + 2, y + 6, kBlack);
}

template <class Display>
void drawMemIcon(Display& d, int x, int y) {
  d.drawRect(x + 1, y, 5, 3, kBlack);
  d.drawRect(x + 1, y + 4, 5, 3, kBlack);
  d.drawPixel(x + 2, y + 1, kBlack);
  d.drawPixel(x + 2, y + 5, kBlack);
}

template <class Display>
void drawSolarEmblem(Display& d, int cx, int cy) {
  d.fillCircle(cx, cy, 3, kBlack);
  d.drawCircle(cx, cy, 8, kBlack);
  d.drawCircle(cx, cy, 13, kBlack);
  d.fillCircle(cx + 6, cy - 5, 2, kBlack);
  d.fillCircle(cx - 10, cy + 8, 2, kBlack);
}

template <class Display>
void renderSystemPage(Display& d, const Snapshot& s) {
  const bool zh = (s.lang == LANG_ZH);
  char line[48];
  char tz[8];
  const char* ver = s.sys.version ? s.sys.version : "dev";
  const char* bdate = s.sys.buildDate ? s.sys.buildDate : "unknown";
  const char* chip = s.sys.chipModel ? s.sys.chipModel : "ESP32-PICO";
  formatUtcOffset(s.tzOffsetMin, tz, sizeof(tz));

  drawTagIcon(d, 5, 34);
  drawChipIcon(d, 5, 51);
  drawScreenIcon(d, 5, 68);
  drawClockIcon(d, 5, 85);
  drawMiniBatIcon(d, 5, 102);
  drawBoltIcon(d, 5, 119);
  drawMemIcon(d, 5, 136);

  if (zh) {
    std::snprintf(line, sizeof(line), "版本 %.8s (%.10s)", ver, bdate);
    drawZhText(d, 16, 32, line);

    std::snprintf(line, sizeof(line), "芯片 %.14s %dMHz", chip, s.sys.cpuMHz);
    drawZhText(d, 16, 49, line);

    drawZhText(d, 16, 66, "屏幕 200x200 1位黑白");

    std::snprintf(line, sizeof(line), "时钟 BM8563 UTC%s", tz);
    drawZhText(d, 16, 83, line);

    std::snprintf(line, sizeof(line), "电池 %dmV (~%d%%)", s.millivolts, s.battery);
    drawZhText(d, 16, 100, line);

    std::snprintf(line, sizeof(line), "充电 %s",
                  s.sys.hasChargeDetect ? (s.charging ? "充电中" : "放电中")
                                        : "无硬件检测");
    drawZhText(d, 16, 117, line);

    std::snprintf(line, sizeof(line), "存储 %dMB闪存 %dKB内存",
                  s.sys.flashMB, s.sys.freeHeapKB);
    drawZhText(d, 16, 134, line);
  } else {
    std::snprintf(line, sizeof(line), "FW   %.8s (%.10s)", ver, bdate);
    text(d, 16, 34, line);

    std::snprintf(line, sizeof(line), "MCU  %.14s %dMHz", chip, s.sys.cpuMHz);
    text(d, 16, 51, line);

    text(d, 16, 68, "EPD  200x200 1-BIT MONO");

    std::snprintf(line, sizeof(line), "RTC  BM8563 UTC%s", tz);
    text(d, 16, 85, line);

    std::snprintf(line, sizeof(line), "BAT  %dmV (~%d%%) ADC", s.millivolts, s.battery);
    text(d, 16, 102, line);

    std::snprintf(line, sizeof(line), "CHG  %s",
                  s.sys.hasChargeDetect ? (s.charging ? "CHARGING" : "DISCHARGING")
                                        : "N/A (NO HW SENSE)");
    text(d, 16, 119, line);

    std::snprintf(line, sizeof(line), "MEM  %dMB FLASH / %dKB RAM",
                  s.sys.flashMB, s.sys.freeHeapKB);
    text(d, 16, 136, line);
  }

  drawDottedLine(d, 6, 155, 194, 155);
  drawDotIcon(d, 6, 165);
  if (zh) {
    drawZhText(d, 16, 162, "语言");
  } else {
    text(d, 16, 164, "LANG");
  }

  if (!zh) {
    d.fillRect(92, 161, 44, 15, kBlack);
    d.setTextColor(kWhite, kBlack);
    text(d, 108, 165, "EN");
    d.setTextColor(kBlack, kWhite);
    d.drawRect(144, 161, 48, 15, kBlack);
    drawZhText(d, 156, 162, "中文", 1, kBlack);
  } else {
    d.drawRect(92, 161, 44, 15, kBlack);
    text(d, 108, 165, "EN");
    d.fillRect(144, 161, 48, 15, kBlack);
    drawZhText(d, 156, 162, "中文", 1, kWhite);
  }
}

template <class Display>
void renderAboutPage(Display& d, const Snapshot& s) {
  char line[48];
  const char* ver = s.sys.version ? s.sys.version : "dev";
  const char* bdate = s.sys.buildDate ? s.sys.buildDate : "unknown";

  drawSolarEmblem(d, 18, 52);
  if (s.lang == LANG_ZH) {
    std::snprintf(line, sizeof(line), "CoreInk Solar v%.10s", ver);
    drawZhText(d, 36, 34, line);
    std::snprintf(line, sizeof(line), "构建日期 %.12s", bdate);
    drawZhText(d, 36, 48, line);
    drawZhText(d, 36, 62, "作者 Yebai Zhao");

    drawDottedLine(d, 6, 77, 194, 77);
    drawZhText(d, 6, 82, "数据来源");
    drawZhText(d, 6, 96, "轨道: NASA/JPL 表1");
    drawZhText(d, 6, 109, "  J2000 近似 (1800-2050)");
    drawZhText(d, 6, 122, "月图: NASA LRO 地形图");

    drawDottedLine(d, 6, 136, 194, 136);
    drawZhText(d, 6, 141, "版权与致谢");
    drawZhText(d, 6, 155, "NASA 数据属公有领域 · M5GFX");
    drawZhText(d, 6, 168, "字体: ZLabs Pixel 12px");
    return;
  }

  std::snprintf(line, sizeof(line), "CoreInk Solar v%.10s", ver);
  text(d, 36, 36, line);
  std::snprintf(line, sizeof(line), "Build %.12s", bdate);
  text(d, 36, 49, line);
  text(d, 36, 62, "Design by Yebai Zhao");

  drawDottedLine(d, 6, 77, 194, 77);
  text(d, 6, 84, "DATA SOURCES");
  text(d, 6, 97, "Orbits: NASA/JPL Table 1");
  text(d, 6, 109, "  J2000 approx (1800-2050)");
  text(d, 6, 121, "Moon: NASA LRO CGI Kit");

  drawDottedLine(d, 6, 135, 194, 135);
  text(d, 6, 142, "CREDITS & NOTICE");
  text(d, 6, 155, "NASA data: Public Domain");
  text(d, 6, 167, "Libs: M5GFX / ZLabs 12px");
}

template <class Display>
void renderSkyPage(Display& d, const AstroCache& c, uint8_t lang) {
  const bool zh = (lang == LANG_ZH);
  constexpr int cx = 100;
  const int cy = zh ? 91 : 89;
  const int rOuter = zh ? 43 : 46;
  constexpr double rad = 3.14159265358979323846 / 180.0;
  constexpr int kPlanets[7] = {0, 1, 3, 4, 5, 6, 7};
  constexpr int kRadiiEn[7] = {15, 20, 25, 30, 34, 38, 42};
  constexpr int kRadiiZh[7] = {15, 19, 23, 27, 31, 35, 39};
  const SkyView& e = c.sky;

  d.drawCircle(cx, cy, rOuter, kBlack);
  for (int deg = 0; deg < 360; deg += 15) {
    const double a = deg * rad;
    const int r0 = (deg % 90 == 0) ? rOuter - 4 : rOuter - 2;
    d.drawLine(std::lround(cx + r0 * std::cos(a)),
               std::lround(cy - r0 * std::sin(a)),
               std::lround(cx + rOuter * std::cos(a)),
               std::lround(cy - rOuter * std::sin(a)), kBlack);
  }
  for (int sign : {-1, 1}) {
    const double a = (90.0 + sign * 15.0) * rad;
    for (int r = 9; r < rOuter - 2; r += 4) {
      d.drawPixel(std::lround(cx + r * std::cos(a)),
                  std::lround(cy - r * std::sin(a)), kBlack);
    }
  }

  Rect cardinalRects[4];
  if (zh) {
    cardinalRects[0] = {88, 30, 24, 12};
    cardinalRects[1] = {88, 136, 24, 12};
    cardinalRects[2] = {22, 85, 24, 12};
    cardinalRects[3] = {154, 85, 24, 12};
    drawZhText(d, 88, 30, "太阳");
    drawZhText(d, 88, 136, "冲日");
    drawZhText(d, 22, 85, "傍晚");
    drawZhText(d, 154, 85, "清晨");
  } else {
    cardinalRects[0] = {91, 30, 18, 8};
    cardinalRects[1] = {91, 139, 18, 8};
    cardinalRects[2] = {24, 85, 18, 8};
    cardinalRects[3] = {154, 85, 24, 8};
    text(d, 91, 30, "SUN");
    text(d, 91, 139, "OPP");
    text(d, 24, 85, "EVE");
    text(d, 154, 85, "MORN");
  }

  const int boxW = zh ? 12 : 18;
  const int boxH = zh ? 12 : 8;
  int px[7]{};
  int py[7]{};
  Rect labels[7]{};
  for (int i = 0; i < 7; ++i) {
    const int pIdx = kPlanets[i];
    const double a = (90.0 + e.signedElongDeg[pIdx]) * rad;
    const int r = zh ? kRadiiZh[e.distRank[pIdx]] : kRadiiEn[e.distRank[pIdx]];
    px[i] = std::lround(cx + r * std::cos(a));
    py[i] = std::lround(cy - r * std::sin(a));
  }
  for (int i = 0; i < 7; ++i) {
    double best = 1e12;
    Rect chosen{px[i] - boxW / 2, py[i] - boxH / 2, boxW, boxH};
    for (int dx = -27; dx <= 18; dx += 3) {
      for (int dy = -20; dy <= 16; dy += 3) {
        const Rect candidate{px[i] + dx, py[i] + dy, boxW, boxH};
        if (candidate.x < 10 || candidate.x + boxW > 190 ||
            candidate.y < 32 || candidate.y + boxH > 147) {
          continue;
        }
        double score = (dx + boxW / 2) * (dx + boxW / 2) +
                       (dy + boxH / 2) * (dy + boxH / 2);
        for (int k = 0; k < i; ++k) {
          if (intersects(candidate, labels[k], 2)) {
            score += 10000;
          }
        }
        for (int k = 0; k < 7; ++k) {
          const int mr = (kPlanets[k] == e.bestIdx) ? 5 : 3;
          if (intersects(candidate,
                         {px[k] - mr, py[k] - mr, 2 * mr + 1, 2 * mr + 1}, 1)) {
            score += 10000;
          }
        }
        if (intersects(candidate, {cx - 6, cy - 6, 13, 13}, 1)) {
          score += 10000;
        }
        if (intersects(candidate, {cx - 5, cy - rOuter - 5, 11, 11}, 1)) {
          score += 10000;
        }
        for (const Rect& cr : cardinalRects) {
          if (intersects(candidate, cr, 2)) {
            score += 10000;
          }
        }
        if (score < best) {
          best = score;
          chosen = candidate;
        }
      }
    }
    labels[i] = chosen;
  }

  for (int i = 0; i < 7; ++i) {
    d.drawLine(px[i], py[i], labels[i].x + boxW / 2, labels[i].y + boxH / 2, kBlack);
  }
  for (int i = 0; i < 7; ++i) {
    d.fillRect(labels[i].x - 1, labels[i].y - 1, boxW + 2, boxH + 2, kWhite);
    if (zh) {
      drawZhText(d, labels[i].x, labels[i].y, planetCharZh(kPlanets[i]));
    } else {
      text(d, labels[i].x, labels[i].y, shortNames[kPlanets[i]]);
    }
  }

  d.fillCircle(cx, cy - rOuter, 4, kWhite);
  d.drawCircle(cx, cy - rOuter, 4, kBlack);
  d.fillCircle(cx, cy - rOuter, 1, kBlack);

  d.fillCircle(cx, cy, 2, kBlack);
  d.drawCircle(cx, cy, 5, kBlack);

  for (int i = 0; i < 7; ++i) {
    d.fillCircle(px[i], py[i], 2, kBlack);
    if (kPlanets[i] == e.bestIdx) {
      d.drawCircle(px[i], py[i], 4, kBlack);
    }
  }

  drawDottedLine(d, 6, 150, 194, 150);
  char buf[40];
  if (zh) {
    std::snprintf(buf, sizeof(buf), "最近 %s %.2fAU",
                  planetShortZh(e.nearestIdx), e.nearestDistAU);
    drawZhText(d, 6, 154, buf);
    std::snprintf(buf, sizeof(buf), "日距 %.3fAU", e.sunDistAU);
    drawZhRight(d, 194, 154, buf);

    std::snprintf(buf, sizeof(buf), "最佳 %s %.0f°%s",
                  planetShortZh(e.bestIdx), e.bestElongDeg,
                  e.bestEvening ? "东" : "西");
    drawZhText(d, 6, 169, buf);
    std::snprintf(buf, sizeof(buf), "速度 %.1fkm/s", e.speedKmS);
    drawZhRight(d, 194, 169, buf);
    return;
  }

  std::snprintf(buf, sizeof(buf), "NEAR %s %.2fAU",
                shortNames[e.nearestIdx], e.nearestDistAU);
  text(d, 6, 156, buf);
  std::snprintf(buf, sizeof(buf), "SUN %.3fAU", e.sunDistAU);
  textRight(d, 194, 156, buf);

  std::snprintf(buf, sizeof(buf), "BEST %s %.1f%c",
                shortNames[e.bestIdx], e.bestElongDeg,
                e.bestEvening ? 'E' : 'W');
  text(d, 6, 171, buf);
  std::snprintf(buf, sizeof(buf), "SPD %.1fkm/s", e.speedKmS);
  textRight(d, 194, 171, buf);
}

struct HelpRow {
  const char* term;
  const char* desc;
};

template <class Display>
void renderHelpBody(Display& d, const char* subtitle, const HelpRow* rows,
                    int count, uint8_t lang) {
  if (lang == LANG_ZH) {
    d.fillRect(6, 31, 28, 14, kBlack);
    drawZhText(d, 8, 32, "说明", 1, kWhite);
    drawZhText(d, 40, 32, subtitle, 1, kBlack);
    drawDottedLine(d, 6, 47, 194, 47);
    const int step = (count <= 6) ? 20 : 18;
    constexpr int startY = 52;
    for (int i = 0; i < count; ++i) {
      const int y = startY + i * step;
      drawZhText(d, 6, y, rows[i].term);
      drawZhText(d, 58, y, rows[i].desc);
    }
    return;
  }

  d.fillRect(6, 31, 33, 11, kBlack);
  d.setTextColor(kWhite, kBlack);
  text(d, 8, 33, "GUIDE");
  d.setTextColor(kBlack, kWhite);
  text(d, 44, 33, subtitle);
  drawDottedLine(d, 6, 45, 194, 45);

  const int step = (count <= 6) ? 19 : (count == 7 ? 18 : (count == 8 ? 16 : 14));
  constexpr int startY = 51;
  for (int i = 0; i < count; ++i) {
    const int y = startY + i * step;
    text(d, 6, y, rows[i].term);
    text(d, 48, y, rows[i].desc);
  }
}

template <class Display>
void renderHelp(Display& d, const Snapshot& s, int page) {
  static constexpr HelpRow kSkyHelpZh[] = {
      {"太阳", "顶部太阳 (±15°眩光区)"},
      {"冲日", "底部180°整夜易观测"},
      {"傍晚", "太阳东侧: 日落后可见"},
      {"清晨", "太阳西侧: 日出前可见"},
      {"圆环", "按地距排序 · 双圈最佳"},
      {"最近", "距地球最近行星(AU)"},
      {"速度", "地球当前公转线速度"},
  };
  static constexpr HelpRow kPlanetsHelpZh[] = {
      {"天体", "按轨道由近及远排列"},
      {"黄经", "日心黄道经度(0-360°)"},
      {"日距", "行星到太阳距离(AU)"},
      {"1 AU", "日地平均距离 1.5亿km"},
      {"地球*", "按地月质心位置计算"},
      {"J2000", "NASA/JPL 近似星历"},
  };
  static constexpr HelpRow kInnerHelpZh[] = {
      {"黄经", "行星公转日心经度"},
      {"日距地距", "到太阳 / 地球(AU)"},
      {"距角", "与太阳夹角(东昏西晨)"},
      {"照亮", "太阳照亮行星盘比例"},
      {"光时", "星光传到地球分钟数"},
      {"公转", "当前公转周期进度(%)"},
      {"相角", "日-行星-地三者夹角"},
  };
  static constexpr HelpRow kMoonHelpZh[] = {
      {"月面图", "NASA LRO 高程3D阴影图"},
      {"照亮", "月面被太阳照亮比例"},
      {"月龄", "距上次新月已过天数"},
      {"地距", "地心到月心距离(km)"},
      {"视径", "地球上看月亮直径角分"},
      {"黄纬", "偏离黄道面角度(±5.1°)"},
      {"轴倾", "地心北向上自转轴倾角"},
  };
  static constexpr HelpRow kJupiterHelpZh[] = {
      {"一二三四", "四大伽利略卫星编号"},
      {"实心空心", "实心在木星前 · 空心在后"},
      {"西 / 东", "望远镜视场东西方位"},
      {"黄经", "日心黄经 · 日距地距"},
      {"光时", "星光飞到地球分钟数"},
      {"距角", "与太阳夹角(东昏西晨)"},
      {"公转", "当前轨道周期(11.9年)"},
  };
  static constexpr HelpRow kSaturnHelpZh[] = {
      {"倾角", "土星环倾角(+北/-南)"},
      {"卫六", "土卫六泰坦实时位置"},
      {"实心空心", "实心在行星前 · 空心在后"},
      {"黄经", "日心黄经 · 日距地距"},
      {"光时", "星光飞到地球分钟数"},
      {"距角", "与太阳夹角(东昏西晨)"},
      {"公转", "当前轨道周期(29.5年)"},
  };
  static constexpr HelpRow kUranusHelpZh[] = {
      {"横卧轴", "97.8°横躺自转轴与环"},
      {"黄经", "日心黄经角度(0-360°)"},
      {"日距地距", "到太阳 / 地球(AU)"},
      {"光时", "星光飞到地球小时数(h)"},
      {"距角", "与太阳夹角(东昏西晨)"},
      {"公转", "当前轨道周期(84.0年)"},
  };
  static constexpr HelpRow kNeptuneHelpZh[] = {
      {"卫一", "海卫一逆行轨道位置"},
      {"实心空心", "实心在行星前 · 空心在后"},
      {"西 / 东", "相对海王星视场东西方"},
      {"黄经", "日心黄经 · 日距地距"},
      {"光时", "星光飞到地球小时数(h)"},
      {"距角", "与太阳夹角(东昏西晨)"},
      {"公转", "当前轨道周期(165年)"},
  };

  static constexpr HelpRow kSkyHelp[] = {
      {"SUN", "Sun dir (+-15d glare)"},
      {"OPP", "Opposite Sun (all night)"},
      {"EVE", "East: visible after dusk"},
      {"MORN", "West: visible pre-dawn"},
      {"RING", "Order = Earth dist rank"},
      {"NEAR", "Closest planet now (AU)"},
      {"BEST", "Widest from Sun (ringed)"},
      {"SPD", "Earth orbital speed"},
  };
  static constexpr HelpRow kPlanetsHelp[] = {
      {"BODY", "Planet in orbit order"},
      {"LON", "Ecliptic angle (0-360d)"},
      {"SUN/AU", "Distance from Sun in AU"},
      {"1 AU", "Avg Earth-Sun ~150M km"},
      {"EARTH*", "Earth-Moon mass center"},
      {"J2000", "NASA/JPL approx orbits"},
  };
  static constexpr HelpRow kInnerHelp[] = {
      {"LON", "Angle around Sun (deg)"},
      {"SUN", "Dist to Sun (AU)"},
      {"GEO", "Dist to Earth (AU)"},
      {"ELONG", "Angle from Sun (E/W)"},
      {"ILLUM", "Lit disc fraction (%)"},
      {"LIGHT", "Light travel to Earth"},
      {"ORBIT", "Progress in planet year"},
      {"PHASE", "Sun-planet-Earth angle"},
      {"E / W", "Evening dusk / dawn sky"},
  };
  static constexpr HelpRow kMoonHelp[] = {
      {"DISC", "3D NASA LRO craters map"},
      {"ILLUM", "Lit face percent (0-100)"},
      {"AGE", "Days since New Moon"},
      {"DIST", "Earth-Moon center (km)"},
      {"DIAM", "Apparent size (arcmin)"},
      {"LAT", "Height off ecliptic (d)"},
      {"TILT", "North pole tilt (deg)"},
      {"WAX/W", "Waxing=grow Waning=fade"},
  };
  static constexpr HelpRow kJupiterHelp[] = {
      {"IO/EU", "Io / Europa (moons)"},
      {"GA/CA", "Ganymede / Callisto"},
      {"DOT/O", "Solid=front Hollow=back"},
      {"LON", "Angle around Sun (deg)"},
      {"SUN", "Dist to Sun (AU)"},
      {"GEO", "Dist to Earth (AU)"},
      {"LIGHT", "Light time to Earth (m)"},
      {"ELONG", "Angle from Sun (E/W)"},
      {"ORBIT", "Orbit progress (11.9y)"},
  };
  static constexpr HelpRow kSaturnHelp[] = {
      {"B +/-", "Ring tilt (+N/-S facing)"},
      {"TI", "Titan (largest moon)"},
      {"DOT/O", "Solid=front Hollow=back"},
      {"LON", "Angle around Sun (deg)"},
      {"SUN", "Dist to Sun (AU)"},
      {"GEO", "Dist to Earth (AU)"},
      {"LIGHT", "Light time to Earth (m)"},
      {"ELONG", "Angle from Sun (E/W)"},
      {"ORBIT", "Orbit progress (29.5y)"},
  };
  static constexpr HelpRow kUranusHelp[] = {
      {"AXIS", "97.8d sideways spin axis"},
      {"RING", "Faint dark ring plane"},
      {"LON", "Angle around Sun (deg)"},
      {"SUN", "Dist to Sun (AU)"},
      {"GEO", "Dist to Earth (AU)"},
      {"LIGHT", "Light time to Earth (h)"},
      {"ELONG", "Angle from Sun (E/W)"},
      {"ORBIT", "Orbit progress (84.0y)"},
  };
  static constexpr HelpRow kNeptuneHelp[] = {
      {"TR", "Triton (retrograde moon)"},
      {"DOT/O", "Solid=front Hollow=back"},
      {"W / E", "West / East of Neptune"},
      {"LON", "Angle around Sun (deg)"},
      {"SUN", "Dist to Sun (AU)"},
      {"GEO", "Dist to Earth (AU)"},
      {"LIGHT", "Light time to Earth (h)"},
      {"ELONG", "Angle from Sun (E/W)"},
      {"ORBIT", "Orbit progress (165y)"},
  };
  static constexpr HelpRow kSystemHelp[] = {
      {"FW", "Firmware ver & build"},
      {"MCU", "ESP32 chip & CPU clock"},
      {"EPD", "E-paper display spec"},
      {"RTC", "Clock chip & saved TZ"},
      {"BAT", "Voltage & est. charge"},
      {"CHG", "No charge-sense pin"},
      {"MEM", "Flash size & free RAM"},
  };

  const bool zh = (s.lang == LANG_ZH);
  d.fillScreen(kWhite);
  d.setTextColor(kBlack, kWhite);
  renderHeader(d, s, page, false, true);
  switch (page) {
    case PAGE_SOLAR_DIAL:
      renderAboutPage(d, s);
      break;
    case PAGE_SKY:
      renderHelpBody(d, zh ? "地球视角可见行星盘" : "Planets from Earth",
                     zh ? kSkyHelpZh : kSkyHelp, zh ? 7 : 8, s.lang);
      break;
    case PAGE_PLANET_TABLE:
      renderHelpBody(d, zh ? "八大行星实时星历" : "All 8 planets snapshot",
                     zh ? kPlanetsHelpZh : kPlanetsHelp, 6, s.lang);
      break;
    case PAGE_MERCURY:
      renderHelpBody(d, zh ? "水星轨道与相位" : "Mercury orbit & phase",
                     zh ? kInnerHelpZh : kInnerHelp, zh ? 7 : 9, s.lang);
      break;
    case PAGE_VENUS:
      renderHelpBody(d, zh ? "金星轨道与相位" : "Venus orbit & phase",
                     zh ? kInnerHelpZh : kInnerHelp, zh ? 7 : 9, s.lang);
      break;
    case PAGE_EARTH_MOON:
      renderHelpBody(d, zh ? "月相与地月几何参数" : "Lunar phase & geometry",
                     zh ? kMoonHelpZh : kMoonHelp, zh ? 7 : 8, s.lang);
      break;
    case PAGE_MARS:
      renderHelpBody(d, zh ? "火星轨道与相位" : "Mars orbit & phase",
                     zh ? kInnerHelpZh : kInnerHelp, zh ? 7 : 9, s.lang);
      break;
    case PAGE_JUPITER:
      renderHelpBody(d, zh ? "木星与四大伽利略卫星" : "Jupiter & 4 big moons",
                     zh ? kJupiterHelpZh : kJupiterHelp, zh ? 7 : 9, s.lang);
      break;
    case PAGE_SATURN:
      renderHelpBody(d, zh ? "土星环倾角与土卫六" : "Saturn rings & Titan",
                     zh ? kSaturnHelpZh : kSaturnHelp, zh ? 7 : 9, s.lang);
      break;
    case PAGE_URANUS:
      renderHelpBody(d, zh ? "天王星横卧轴与环带" : "Uranus sideways axis",
                     zh ? kUranusHelpZh : kUranusHelp, zh ? 6 : 8, s.lang);
      break;
    case PAGE_NEPTUNE:
      renderHelpBody(d, zh ? "海王星与海卫一视场" : "Neptune & Triton",
                     zh ? kNeptuneHelpZh : kNeptuneHelp, zh ? 7 : 9, s.lang);
      break;
    case PAGE_SYSTEM:
      if (!zh) {
        renderHelpBody(d, "Device hardware status", kSystemHelp, 7, LANG_EN);
      }
      break;
    default:
      break;
  }
  renderFooter(d, s, page, false, true);
}

template <class Display>
void render(Display& d, const Snapshot& s, const AstroCache& c, int page) {
  d.fillScreen(kWhite);
  d.setTextColor(kBlack, kWhite);
  renderHeader(d, s, page, false);
  switch (page) {
    case PAGE_SOLAR_DIAL:
      renderSolarDialPage(d, c, s.lang);
      break;
    case PAGE_SKY:
      renderSkyPage(d, c, s.lang);
      break;
    case PAGE_PLANET_TABLE:
      renderPlanetTablePage(d, c, s.lang);
      break;
    case PAGE_MERCURY:
      renderInnerPlanetPage(d, c, 0, s.lang);
      break;
    case PAGE_VENUS:
      renderInnerPlanetPage(d, c, 1, s.lang);
      break;
    case PAGE_EARTH_MOON:
      renderEarthMoonPage(d, c, s.lang);
      break;
    case PAGE_MARS:
      renderInnerPlanetPage(d, c, 3, s.lang);
      break;
    case PAGE_JUPITER:
      renderJupiterPage(d, c, s.lang);
      break;
    case PAGE_SATURN:
      renderSaturnPage(d, c, s.lang);
      break;
    case PAGE_URANUS:
      renderUranusPage(d, c, s.lang);
      break;
    case PAGE_NEPTUNE:
      renderNeptunePage(d, c, s.lang);
      break;
    case PAGE_SYSTEM:
      renderSystemPage(d, s);
      break;
    default:
      break;
  }
  renderFooter(d, s, page, false);
}

}  // namespace solar
