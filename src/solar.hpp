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
    case PAGE_ABOUT:
      return "ABOUT";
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
  char line[12];
  std::snprintf(line, sizeof(line), "%02d:%02d:%02d", s.hour, s.minute, s.second);
  d.setTextSize(1);
  d.setTextColor(kBlack, kWhite);
  d.fillRect(147, 2, 50, 10, kWhite);
  text(d, 148, 3, line);
}

template <class Display>
void renderHeader(Display& d, const Snapshot& s, int page, bool sleeping) {
  constexpr int rightEdge = 196;
  d.setTextColor(kBlack, kWhite);
  d.fillRect(0, 0, 200, 28, kWhite);

  d.setTextSize(2);
  text(d, 4, 6, pageTitle(page));
  d.setTextSize(1);

  if (sleeping) {
    d.fillRect(112, 1, 33, 11, kBlack);
    d.setTextColor(kWhite, kBlack);
    text(d, 114, 3, "SLEEP");
    d.setTextColor(kBlack, kWhite);
  } else {
    d.drawRect(112, 1, 33, 11, kBlack);
    text(d, 114, 3, "AWAKE");
  }
  renderClock(d, s);

  char line[16];
  std::snprintf(line, sizeof(line), "%04d-%02d-%02d", s.year, s.month, s.day);
  textRight(d, rightEdge, 16, line);
  d.drawLine(4, 27, 195, 27, kBlack);
}

template <class Display>
void renderFooter(Display& d, const Snapshot& s, int page, bool sleeping) {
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

    drawDotIcon(d, 60, 191);
    text(d, 68, 190, page == PAGE_SOLAR_DIAL ? "ABOUT" : "HOME");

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

  float errBuf[2][108];
  float nzBuf[2][108];
  bool litBuf[2][108];
  uint8_t rowBlack[108];

  float* errCur = errBuf[0];
  float* errNxt = errBuf[1];
  float* nzCur = nzBuf[0];
  float* nzNxt = nzBuf[1];
  bool* litCur = litBuf[0];
  bool* litNxt = litBuf[1];

  auto prepareRow = [&](int row, float* nzRow, bool* litRow, int& cMin, int& cMax) {
    if (row < 0 || row >= width) {
      cMin = 1;
      cMax = 0;
      std::fill(litRow, litRow + width, false);
      return;
    }
    const int dy = row - r;
    const int xSpan = static_cast<int>(std::sqrt(static_cast<float>(r2Max - dy * dy)));
    cMin = r - xSpan;
    cMax = r + xSpan;
    for (int col = 0; col < cMin; ++col) {
      litRow[col] = false;
    }
    for (int col = cMax + 1; col < width; ++col) {
      litRow[col] = false;
    }
    const float ny = dy * invR;
    const float nyTerm = 1.0f - ny * ny;
    const float yLight = ny * ly;
    for (int col = cMin; col <= cMax; ++col) {
      const float nx = (col - r) * invR;
      const float z2 = nyTerm - nx * nx;
      const float nz = (z2 > 0.0f) ? std::sqrt(z2) : 0.0f;
      nzRow[col] = nz;
      litRow[col] = (nx * lx + yLight + nz * lz) > 0.0f;
    }
  };

  std::fill(errCur, errCur + width, 0.0f);
  int cMinCur = 1;
  int cMaxCur = 0;
  prepareRow(0, nzCur, litCur, cMinCur, cMaxCur);

  for (int row = 0; row < width; ++row) {
    const int dy = row - r;
    int cMinNxt = 1;
    int cMaxNxt = 0;
    prepareRow(row + 1, nzNxt, litNxt, cMinNxt, cMaxNxt);
    if (cMinNxt <= cMaxNxt) {
      std::fill(errNxt + cMinNxt, errNxt + cMaxNxt + 1, 0.0f);
    }

    const float ny = dy * invR;
    const float yLight = ny * ly;
    const int dir = (row & 1) ? -1 : 1;
    const int startCol = (dir > 0) ? cMinCur : cMaxCur;
    const int endCol = (dir > 0) ? (cMaxCur + 1) : (cMinCur - 1);

    for (int col = startCol; col != endCol; col += dir) {
      if (!litCur[col]) {
        rowBlack[col] = 1;
        continue;
      }

      const float nx = (col - r) * invR;
      const float nz = nzCur[col];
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
      const int idx10 = idx00 + 1;
      const int idx01 = idx00 + kMoonMapSize;
      const int idx11 = idx01 + 1;

      const float a00 = static_cast<float>(kMoonAlbedo[idx00]);
      const float a10 = static_cast<float>(kMoonAlbedo[idx10]);
      const float a01 = static_cast<float>(kMoonAlbedo[idx01]);
      const float a11 = static_cast<float>(kMoonAlbedo[idx11]);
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

      const float ls = std::min(1.0f, (1.65f * ndotl0 + 0.18f) / (ndotl0 + 0.28f * nz + 0.18f));
      const float relief = clampf((ndotl + 0.08f) / (ndotl0 + 0.08f), 0.38f, 1.45f);
      const float target = clampf(albedoLut[albedoIdx] * ls * relief, 0.0f, 1.0f);

      const float sample = clampf(target + errCur[col], 0.0f, 1.0f);
      const bool isWhite = sample >= 0.5f;
      const float err = sample - (isWhite ? 1.0f : 0.0f);
      rowBlack[col] = isWhite ? 0 : 1;

      const int cFwd = col + dir;
      const int cBack = col - dir;
      if (cFwd >= cMinCur && cFwd <= cMaxCur && litCur[cFwd]) {
        errCur[cFwd] += err * (7.0f / 16.0f);
      }
      if (cBack >= cMinNxt && cBack <= cMaxNxt && litNxt[cBack]) {
        errNxt[cBack] += err * (3.0f / 16.0f);
      }
      if (col >= cMinNxt && col <= cMaxNxt && litNxt[col]) {
        errNxt[col] += err * (5.0f / 16.0f);
      }
      if (cFwd >= cMinNxt && cFwd <= cMaxNxt && litNxt[cFwd]) {
        errNxt[cFwd] += err * (1.0f / 16.0f);
      }
    }

    int col = cMinCur;
    while (col <= cMaxCur) {
      if (!rowBlack[col]) {
        ++col;
        continue;
      }
      const int runStart = col;
      while (col <= cMaxCur && rowBlack[col]) {
        ++col;
      }
      d.fillRect(cx - r + runStart, cy + dy, col - runStart, 1, kBlack);
    }

    std::swap(errCur, errNxt);
    std::swap(nzCur, nzNxt);
    std::swap(litCur, litNxt);
    cMinCur = cMinNxt;
    cMaxCur = cMaxNxt;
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

template <class Display>
void renderAboutPage(Display& d, const Snapshot& s) {
  char line[40];
  const char* ver = s.sys.version ? s.sys.version : "dev";
  const char* chip = s.sys.chipModel ? s.sys.chipModel : "ESP32-PICO";

  std::snprintf(line, sizeof(line), "FW   COREINK SOLAR %.10s", ver);
  text(d, 4, 35, line);
  std::snprintf(line, sizeof(line), "MCU  %.15s %dMHz", chip, s.sys.cpuMHz);
  text(d, 4, 51, line);
  text(d, 4, 67, "EPD  200x200 1-BIT MONO");
  text(d, 4, 83, "RTC  BM8563 UTC+08:00");
  std::snprintf(line, sizeof(line), "BAT  %dmV (~%d%%) ADC", s.millivolts, s.battery);
  text(d, 4, 99, line);
  std::snprintf(line, sizeof(line), "CHG  %s",
                s.sys.hasChargeDetect ? (s.charging ? "CHARGING" : "DISCHARGING")
                                      : "N/A (NO HW SENSE)");
  text(d, 4, 115, line);
  std::snprintf(line, sizeof(line), "MEM  %dMB FLASH / %dKB RAM",
                s.sys.flashMB, s.sys.freeHeapKB);
  text(d, 4, 131, line);
  std::snprintf(line, sizeof(line), "WAKE %s",
                s.sys.alarmWake ? "AUTO 00:00 ALARM" : "MANUAL PWR KEY");
  text(d, 4, 147, line);
  text(d, 4, 163, "MOD  JPL TAB1 1800-2050");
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
    case PAGE_ABOUT:
      renderAboutPage(d, s);
      break;
    default:
      break;
  }
  renderFooter(d, s, page, false);
}

}  // namespace solar
