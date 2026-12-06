#pragma once
#include "moon_map.hpp"
#include "ui_chrome.hpp"

namespace solar {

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

}  // namespace solar
