#pragma once
#include "pages_help.hpp"
#include "planet_shaders.hpp"
#include "ui_chrome.hpp"

namespace solar {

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

template <class Display>
void render(Display& d, const Snapshot& s, const AstroCache& c, int page,
            bool sleeping = false) {
  d.fillScreen(kWhite);
  d.setTextColor(kBlack, kWhite);
  renderHeader(d, s, page, sleeping);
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
  renderFooter(d, s, page, sleeping);
}

}  // namespace solar
