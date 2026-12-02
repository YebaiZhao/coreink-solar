#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "ephemeris.hpp"
#include "moon_map.hpp"

namespace solar {

constexpr int kBlack = 0;
constexpr int kWhite = 0xffff;

inline const char* pageTitle(int page) {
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
  d.setTextColor(kBlack, kWhite);
  d.fillRect(0, 0, 200, 28, kWhite);

  d.setTextSize(2);
  text(d, 4, 6, (showingHelp && page == PAGE_SOLAR_DIAL) ? "ABOUT" : pageTitle(page));
  d.setTextSize(1);

  if (sleeping) {
    d.fillRect(163, 1, 33, 11, kBlack);
    d.setTextColor(kWhite, kBlack);
    text(d, 165, 3, "SLEEP");
    d.setTextColor(kBlack, kWhite);
  } else {
    d.drawRect(129, 1, 33, 11, kBlack);
    text(d, 131, 3, "AWAKE");
    renderClock(d, s);
  }

  char line[16];
  std::snprintf(line, sizeof(line), "%04d-%02d-%02d", s.year, s.month, s.day);
  textRight(d, rightEdge, 16, line);
  d.drawLine(4, 27, 195, 27, kBlack);
}

template <class Display>
void renderFooter(Display& d, const Snapshot& s, int page, bool sleeping,
                  bool showingHelp = false) {
  d.setTextSize(1);
  d.setTextColor(kBlack, kWhite);
  d.fillRect(0, 186, 200, 14, kWhite);
  d.drawLine(4, 186, 195, 186, kBlack);

  char line[16];
  std::snprintf(line, sizeof(line), "%d/%d", page + 1, kPageCount);

  if (sleeping) {
    drawPowerIcon(d, 4, 190);
    text(d, 14, 190, "PWR TO WAKE");
    textRight(d, 168, 190, line);
  } else {
    drawUpIcon(d, 4, 191);
    drawDownIcon(d, 11, 191);
    text(d, 19, 190, line);

    const char* midLabel =
        showingHelp ? "BACK" : ((page == PAGE_SOLAR_DIAL) ? "ABOUT" : "INFO");
    drawDotIcon(d, 60, 191);
    text(d, 68, 190, midLabel);

    drawPowerIcon(d, 114, 190);
    text(d, 124, 190, "SLEEP");
  }
  drawBatteryIcon(d, 178, 190, s.battery, s.charging);
}

template <class Display>
void renderSolarDialPage(Display& d, const AstroCache& c) {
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
    Rect chosen{};
    for (int dx = -27; dx <= 18; dx += 3) {
      for (int dy = -20; dy <= 16; dy += 3) {
        Rect candidate{px[n] + dx, py[n] + dy, 18, 8};
        if (candidate.x < 24 || candidate.x + 18 > 175 ||
            candidate.y < 42 || candidate.y + 8 > 158) {
          continue;
        }
        double score = (dx + 9) * (dx + 9) + (dy + 4) * (dy + 4);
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
    d.drawLine(px[n], py[n], labels[n].x + 9, labels[n].y + 4, kBlack);
  }
  for (int n = 0; n < 8; ++n) {
    d.fillRect(labels[n].x - 1, labels[n].y - 1, 20, 10, kWhite);
    text(d, labels[n].x, labels[n].y, shortNames[n]);
  }
  d.fillCircle(cx, cy, 2, kBlack);
  for (int n = 0; n < 8; ++n) {
    d.fillCircle(px[n], py[n], 2, kBlack);
    if (n == 2) {
      d.drawCircle(px[n], py[n], 4, kBlack);
    }
  }
  text(d, 4, 174, "J2000 ANGLE TRUE; R SCALED");
}

template <class Display>
void renderPlanetTablePage(Display& d, const AstroCache& c) {
  char line[40];
  text(d, 4, 33, "  BODY      LON     SUN/AU");
  for (int n = 0; n < 8; ++n) {
    std::snprintf(
        line, sizeof(line), "%d %-8s %5.1f  %6.3f",
        n + 1, names[n], displayLongitude(c.planets[n].longitude), c.planets[n].distance);
    text(d, 4, 48 + n * 15, line);
  }
  text(d, 4, 173, "*EARTH: EM BARYCENTER");
}

template <class Display>
void drawDiscPhase(Display& d, int cx, int cy, int r, double cosPhase, bool litRight) {
  for (int dy = -r; dy <= r; ++dy) {
    const double span = std::sqrt(static_cast<double>(r * r - dy * dy));
    const double xTerm = cosPhase * span;
    const int xMax = static_cast<int>(std::floor(span + 0.5));
    for (int dx = -xMax; dx <= xMax; ++dx) {
      const bool lit = litRight ? (dx >= -xTerm) : (dx <= xTerm);
      if (!lit) {
        d.drawPixel(cx + dx, cy + dy, kBlack);
      }
    }
  }
  d.drawCircle(cx, cy, r, kBlack);
}

template <class Display>
void renderInnerPlanetPage(Display& d, const AstroCache& c, int idx) {
  const PlanetDetail& det = c.detail[idx];
  const Planet& p = c.planets[idx];
  const Planet& ear = c.planets[2];
  constexpr int cx = 50;
  constexpr int cy = 82;
  const double rEar = (idx == 3) ? 23.0 : 38.0;
  const double aPx = (idx == 0) ? 22.0 : ((idx == 1) ? 27.0 : 37.0);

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

  char line[24];
  std::snprintf(line, sizeof(line), "LON   %5.1fd", displayLongitude(det.helioLon));
  text(d, 102, 38, line);
  std::snprintf(line, sizeof(line), "SUN  %5.3fAU", det.helioDist);
  text(d, 102, 53, line);
  std::snprintf(line, sizeof(line), "GEO  %5.3fAU", det.geoDist);
  text(d, 102, 68, line);
  std::snprintf(line, sizeof(line), "ELONG %4.1f%c", det.elongationDeg, det.eveningStar ? 'E' : 'W');
  text(d, 102, 83, line);
  std::snprintf(line, sizeof(line), "ILLUM   %3d%%", static_cast<int>(std::lround(det.illumination * 100.0)));
  text(d, 102, 98, line);
  std::snprintf(line, sizeof(line), "LIGHT  %4.1fm", det.lightMinutes);
  text(d, 102, 113, line);

  drawDottedLine(d, 6, 134, 194, 134);
  drawDiscPhase(d, 26, 158, 16, std::cos(det.phaseAngleDeg * rad), det.eveningStar);

  std::snprintf(line, sizeof(line), "ORBIT  %3d%%", static_cast<int>(std::lround(det.orbitFrac * 100.0)));
  text(d, 54, 146, line);
  std::snprintf(line, sizeof(line), "%ldd YEAR", std::lround(det.periodDays));
  textRight(d, 194, 146, line);

  std::snprintf(line, sizeof(line), "PHASE %5.1fd", det.phaseAngleDeg);
  text(d, 54, 162, line);
  textRight(d, 194, 162, det.eveningStar ? "EVENING" : "MORNING");
}

inline float clampf(float v, float lo, float hi) {
  return (v < lo) ? lo : ((v > hi) ? hi : v);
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

template <class Display>
void renderEarthMoonPage(Display& d, const AstroCache& c) {
  const MoonData& m = c.moon;
  renderDetailedMoon(d, 55, 107, 50, m);

  char line[24];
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
void renderGiantMetrics(Display& d, const PlanetDetail& det, bool lightInHours) {
  char line[24];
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
void renderJupiterPage(Display& d, const AstroCache& c) {
  const PlanetDetail& det = c.detail[4];
  constexpr int cx = 100;
  constexpr int cy = 74;
  d.drawRect(6, 36, 188, 76, kBlack);
  drawDottedLine(d, 18, cy, 182, cy);
  text(d, 10, 70, "W");
  text(d, 184, 70, "E");

  int mx[4];
  Rect labels[4];
  for (int i = 0; i < 4; ++i) {
    const int rawX = cx + static_cast<int>(std::lround(det.jMoons[i].xRj * 2.8));
    mx[i] = std::max(22, std::min(178, rawX));
  }

  constexpr int candY[4] = {42, 52, 90, 99};
  for (int i = 0; i < 4; ++i) {
    const int lx = std::max(10, std::min(178, mx[i] - 6));
    double best = 1e12;
    Rect chosen{lx, candY[0], 12, 8};
    for (int row : candY) {
      const Rect cand{lx, row, 12, 8};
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
    const int lineEndY = (labels[i].y < cy) ? (labels[i].y + 8) : (labels[i].y - 1);
    d.drawLine(mx[i], cy, mx[i], lineEndY, kBlack);
  }
  for (int i = 0; i < 4; ++i) {
    d.fillRect(labels[i].x - 1, labels[i].y - 1, 14, 10, kWhite);
    text(d, labels[i].x, labels[i].y, det.jMoons[i].code);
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

  renderGiantMetrics(d, det, false);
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
void renderSaturnPage(Display& d, const AstroCache& c) {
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
  const int tiX = (tx + 17 <= 190) ? (tx + 5) : (tx - 16);
  text(d, tiX, std::max(40, std::min(96, ty - 4)), "TI");

  char line[16];
  std::snprintf(line, sizeof(line), "B %+.1fd", det.saturnRingTiltDeg);
  textRight(d, 190, 40, line);

  renderGiantMetrics(d, det, false);
}

template <class Display>
void renderUranusPage(Display& d, const AstroCache& c) {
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

  renderGiantMetrics(d, det, true);
}

template <class Display>
void renderNeptunePage(Display& d, const AstroCache& c) {
  const PlanetDetail& det = c.detail[7];
  constexpr int cx = 100;
  constexpr int cy = 74;
  d.drawRect(6, 36, 188, 76, kBlack);
  drawDottedLine(d, 18, cy, 182, cy);
  text(d, 10, 70, "W");
  text(d, 184, 70, "E");

  const int tx = std::max(22, std::min(178, cx + static_cast<int>(std::lround(det.tritonX * 62.0))));
  const int ty = std::max(44, std::min(102, cy + static_cast<int>(std::lround(det.tritonY * 22.0))));

  const int trX = std::max(12, std::min(176, tx - 6));
  int trY = (ty <= cy) ? std::max(40, ty - 11) : std::min(100, ty + 4);
  if (std::abs(tx - cx) <= 16 && trY > 54 && trY < 90) {
    trY = (ty <= cy) ? 44 : 96;
  }
  const int lineEndY = (trY < ty) ? (trY + 8) : (trY - 1);
  d.drawLine(tx, ty, tx, lineEndY, kBlack);
  d.fillRect(trX - 1, trY - 1, 14, 10, kWhite);
  text(d, trX, trY, "TR");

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

  renderGiantMetrics(d, det, true);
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
  char line[40];
  char tz[8];
  const char* ver = s.sys.version ? s.sys.version : "dev";
  const char* bdate = s.sys.buildDate ? s.sys.buildDate : "unknown";
  const char* chip = s.sys.chipModel ? s.sys.chipModel : "ESP32-PICO";
  formatUtcOffset(s.tzOffsetMin, tz, sizeof(tz));

  drawTagIcon(d, 5, 38);
  std::snprintf(line, sizeof(line), "FW   %.8s (%.10s)", ver, bdate);
  text(d, 16, 38, line);

  drawChipIcon(d, 5, 58);
  std::snprintf(line, sizeof(line), "MCU  %.14s %dMHz", chip, s.sys.cpuMHz);
  text(d, 16, 58, line);

  drawScreenIcon(d, 5, 78);
  text(d, 16, 78, "EPD  200x200 1-BIT MONO");

  drawClockIcon(d, 5, 98);
  std::snprintf(line, sizeof(line), "RTC  BM8563 UTC%s", tz);
  text(d, 16, 98, line);

  drawMiniBatIcon(d, 5, 118);
  std::snprintf(line, sizeof(line), "BAT  %dmV (~%d%%) ADC", s.millivolts, s.battery);
  text(d, 16, 118, line);

  drawBoltIcon(d, 5, 138);
  std::snprintf(line, sizeof(line), "CHG  %s",
                s.sys.hasChargeDetect ? (s.charging ? "CHARGING" : "DISCHARGING")
                                      : "N/A (NO HW SENSE)");
  text(d, 16, 138, line);

  drawMemIcon(d, 5, 158);
  std::snprintf(line, sizeof(line), "MEM  %dMB FLASH / %dKB RAM",
                s.sys.flashMB, s.sys.freeHeapKB);
  text(d, 16, 158, line);
}

template <class Display>
void renderAboutPage(Display& d, const Snapshot& s) {
  char line[40];
  const char* ver = s.sys.version ? s.sys.version : "dev";
  const char* bdate = s.sys.buildDate ? s.sys.buildDate : "unknown";

  drawSolarEmblem(d, 18, 52);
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
  text(d, 6, 167, "Libs: M5Unified / M5GFX");
}

template <class Display>
void renderSkyPage(Display& d, const AstroCache& c) {
  constexpr int cx = 100;
  constexpr int cy = 89;
  constexpr int rOuter = 46;
  constexpr double rad = 3.14159265358979323846 / 180.0;
  constexpr int kPlanets[7] = {0, 1, 3, 4, 5, 6, 7};
  constexpr int kRadii[7] = {15, 20, 25, 30, 34, 38, 42};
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

  const Rect cardinalRects[4] = {
      {91, 30, 18, 8},
      {91, 139, 18, 8},
      {24, 85, 18, 8},
      {154, 85, 24, 8},
  };
  text(d, 91, 30, "SUN");
  text(d, 91, 139, "OPP");
  text(d, 24, 85, "EVE");
  text(d, 154, 85, "MORN");

  int px[7]{};
  int py[7]{};
  Rect labels[7]{};
  for (int i = 0; i < 7; ++i) {
    const int pIdx = kPlanets[i];
    const double a = (90.0 + e.signedElongDeg[pIdx]) * rad;
    const int r = kRadii[e.distRank[pIdx]];
    px[i] = std::lround(cx + r * std::cos(a));
    py[i] = std::lround(cy - r * std::sin(a));
  }
  for (int i = 0; i < 7; ++i) {
    double best = 1e12;
    Rect chosen{px[i] - 9, py[i] - 4, 18, 8};
    for (int dx = -27; dx <= 18; dx += 3) {
      for (int dy = -20; dy <= 16; dy += 3) {
        const Rect candidate{px[i] + dx, py[i] + dy, 18, 8};
        if (candidate.x < 10 || candidate.x + 18 > 190 ||
            candidate.y < 32 || candidate.y + 8 > 147) {
          continue;
        }
        double score = (dx + 9) * (dx + 9) + (dy + 4) * (dy + 4);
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
    d.drawLine(px[i], py[i], labels[i].x + 9, labels[i].y + 4, kBlack);
  }
  for (int i = 0; i < 7; ++i) {
    d.fillRect(labels[i].x - 1, labels[i].y - 1, 20, 10, kWhite);
    text(d, labels[i].x, labels[i].y, shortNames[kPlanets[i]]);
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
  char buf[32];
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
void renderHelpBody(Display& d, const char* subtitle, const HelpRow* rows, int count) {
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

  d.fillScreen(kWhite);
  d.setTextColor(kBlack, kWhite);
  renderHeader(d, s, page, false, true);
  switch (page) {
    case PAGE_SOLAR_DIAL:
      renderAboutPage(d, s);
      break;
    case PAGE_SKY:
      renderHelpBody(d, "Planets from Earth", kSkyHelp, 8);
      break;
    case PAGE_PLANET_TABLE:
      renderHelpBody(d, "All 8 planets snapshot", kPlanetsHelp, 6);
      break;
    case PAGE_MERCURY:
      renderHelpBody(d, "Mercury orbit & phase", kInnerHelp, 9);
      break;
    case PAGE_VENUS:
      renderHelpBody(d, "Venus orbit & phase", kInnerHelp, 9);
      break;
    case PAGE_EARTH_MOON:
      renderHelpBody(d, "Lunar phase & geometry", kMoonHelp, 8);
      break;
    case PAGE_MARS:
      renderHelpBody(d, "Mars orbit & phase", kInnerHelp, 9);
      break;
    case PAGE_JUPITER:
      renderHelpBody(d, "Jupiter & 4 big moons", kJupiterHelp, 9);
      break;
    case PAGE_SATURN:
      renderHelpBody(d, "Saturn rings & Titan", kSaturnHelp, 9);
      break;
    case PAGE_URANUS:
      renderHelpBody(d, "Uranus sideways axis", kUranusHelp, 8);
      break;
    case PAGE_NEPTUNE:
      renderHelpBody(d, "Neptune & Triton", kNeptuneHelp, 9);
      break;
    case PAGE_SYSTEM:
      renderHelpBody(d, "Device hardware status", kSystemHelp, 7);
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
      renderSolarDialPage(d, c);
      break;
    case PAGE_SKY:
      renderSkyPage(d, c);
      break;
    case PAGE_PLANET_TABLE:
      renderPlanetTablePage(d, c);
      break;
    case PAGE_MERCURY:
      renderInnerPlanetPage(d, c, 0);
      break;
    case PAGE_VENUS:
      renderInnerPlanetPage(d, c, 1);
      break;
    case PAGE_EARTH_MOON:
      renderEarthMoonPage(d, c);
      break;
    case PAGE_MARS:
      renderInnerPlanetPage(d, c, 3);
      break;
    case PAGE_JUPITER:
      renderJupiterPage(d, c);
      break;
    case PAGE_SATURN:
      renderSaturnPage(d, c);
      break;
    case PAGE_URANUS:
      renderUranusPage(d, c);
      break;
    case PAGE_NEPTUNE:
      renderNeptunePage(d, c);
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
