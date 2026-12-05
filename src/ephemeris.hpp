#pragma once
#include <cmath>

namespace solar {
constexpr double pi = 3.14159265358979323846;
constexpr double rad = pi / 180.0;

enum Page : int {
  PAGE_SOLAR_DIAL = 0,
  PAGE_SKY = 1,
  PAGE_PLANET_TABLE = 2,
  PAGE_MERCURY = 3,
  PAGE_VENUS = 4,
  PAGE_EARTH_MOON = 5,
  PAGE_MARS = 6,
  PAGE_JUPITER = 7,
  PAGE_SATURN = 8,
  PAGE_URANUS = 9,
  PAGE_NEPTUNE = 10,
  PAGE_SYSTEM = 11,
  kPageCount = 12,
};

inline int pageRefreshHours(int page) {
  if (page == PAGE_JUPITER) {
    return 3;
  }
  if (page == PAGE_EARTH_MOON || page == PAGE_NEPTUNE) {
    return 6;
  }
  return 24;
}

struct WakeDateTime {
  int year;
  int month;
  int day;
  int hour;
  int minute;
};

inline bool isLeapYear(int y) {
  return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

inline int daysInMonth(int y, int m) {
  static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30,
                                    31, 31, 30, 31, 30, 31};
  if (m == 2 && isLeapYear(y)) {
    return 29;
  }
  return (m >= 1 && m <= 12) ? kDays[m - 1] : 30;
}

inline WakeDateTime nextPageWake(int year, int month, int day, int hour,
                                 int minute, int second, int page) {
  auto advanceDay = [](int& y, int& m, int& d) {
    ++d;
    if (d > daysInMonth(y, m)) {
      d = 1;
      ++m;
      if (m > 12) {
        m = 1;
        ++y;
      }
    }
  };

  if (minute == 59 && second >= 55) {
    ++hour;
    if (hour >= 24) {
      hour -= 24;
      advanceDay(year, month, day);
    }
  }

  const int interval = pageRefreshHours(page);
  int nextHour = ((hour / interval) + 1) * interval;
  if (nextHour >= 24) {
    nextHour -= 24;
    advanceDay(year, month, day);
  }
  return {year, month, day, nextHour, 0};
}

// NASA/JPL approximate positions, Table 1 (1800-2050), J2000 ecliptic.
// https://ssd.jpl.nasa.gov/planets/approx_pos.html
constexpr double base[8][6] = {
    {.38709927, .20563593, 7.00497902, 252.25032350, 77.45779628, 48.33076593},
    {.72333566, .00677672, 3.39467605, 181.97909950, 131.60246718, 76.67984255},
    {1.00000261, .01671123, -.00001531, 100.46457166, 102.93768193, 0},
    {1.52371034, .09339410, 1.84969142, -4.55343205, -23.94362959, 49.55953891},
    {5.202887, .04838624, 1.30439695, 34.39644051, 14.72847983, 100.47390909},
    {9.53667594, .05386179, 2.48599187, 49.95424423, 92.59887831, 113.66242448},
    {19.18916464, .04725744, .77263783, 313.23810451, 170.95427630, 74.01692503},
    {30.06992276, .00859048, 1.77004347, -55.12002969, 44.96476227, 131.78422574},
};

constexpr double rate[8][6] = {
    {.00000037, .00001906, -.00594749, 149472.67411175, .16047689, -.12534081},
    {.00000390, -.00004107, -.00078890, 58517.81538729, .00268329, -.27769418},
    {.00000562, -.00004392, -.01294668, 35999.37244981, .32327364, 0},
    {.00001847, .00007882, -.00813131, 19140.30268499, .44441088, -.29257343},
    {-.00011607, -.00013253, -.00183714, 3034.74612775, .21252668, .20469106},
    {-.00125060, -.00050991, .00193609, 1222.49362201, -.41897216, -.28867794},
    {-.00196176, -.00004397, -.00242939, 428.48202785, .40805281, .04240589},
    {.00026291, .00005105, .00035372, 218.45945325, -.32241464, -.00508664},
};

constexpr double kPeriodDays[8] = {
    87.97, 224.70, 365.256, 686.98, 4332.59, 10759.22, 30688.5, 60182.0,
};

constexpr const char* names[] = {
    "MERCURY", "VENUS", "EARTH*", "MARS",
    "JUPITER", "SATURN", "URANUS", "NEPTUNE",
};
constexpr const char* shortNames[] = {
    "MER", "VEN", "EAR", "MAR", "JUP", "SAT", "URA", "NEP",
};

struct Planet {
  double longitude;
  double distance;
  double x;
  double y;
  double z;
  double meanAnomaly;
  double eccentricity;
  double semiMajorAxis;
};

struct MoonData {
  double elongationDeg;
  double illumination;
  double ageDays;
  double distanceKm;
  double brightLimbDeg;
  double axisTiltDeg;
  double tiltFromVertDeg;
  double phaseAngleDeg;
  double eclipticLatDeg;
  double angularDiamArcmin;
  bool waxing;
  const char* phaseName;
};

struct JupiterMoon {
  const char* code;
  double xRj;
  bool inFront;
};

struct PlanetDetail {
  int index;
  double helioLon;
  double helioDist;
  double geoDist;
  double lightMinutes;
  double elongationDeg;
  double phaseAngleDeg;
  double illumination;
  double orbitFrac;
  double perihelionAU;
  double aphelionAU;
  double periodDays;
  bool eveningStar;
  JupiterMoon jMoons[4];
  double saturnRingTiltDeg;
  double titanX;
  double titanY;
  bool titanInFront;
  double tritonX;
  double tritonY;
  bool tritonInFront;
};

constexpr int kDefaultTzOffsetMin = 480;

struct SystemInfo {
  const char* version;
  const char* buildDate;
  const char* chipModel;
  int cpuMHz;
  int flashMB;
  int freeHeapKB;
  bool alarmWake;
  bool hasChargeDetect;
};

enum Lang : uint8_t {
  LANG_EN = 0,
  LANG_ZH = 1,
};

struct Snapshot {
  int year, month, day, hour, minute, second, battery, millivolts;
  int tzOffsetMin = kDefaultTzOffsetMin;
  uint8_t lang = LANG_EN;
  bool charging;
  SystemInfo sys;
};

struct SkyView {
  double sunDistAU = 1.0;
  double lightMinutes = 8.3;
  double speedKmS = 29.8;
  double signedElongDeg[8]{};
  double geoDistAU[8]{};
  int distRank[8]{};
  int nearestIdx = 1;
  double nearestDistAU = 0.0;
  int bestIdx = 4;
  double bestElongDeg = 0.0;
  bool bestEvening = true;
};

struct AstroCache {
  bool hasSolar = false;
  bool hasSky = false;
  bool hasMoon = false;
  bool hasDetail[8] = {};
  Planet planets[8]{};
  SkyView sky{};
  MoonData moon{};
  PlanetDetail detail[8]{};

  void invalidate() {
    hasSolar = false;
    hasSky = false;
    hasMoon = false;
    for (bool& flag : hasDetail) {
      flag = false;
    }
  }
};

inline double wrap360(double deg) {
  const double r = std::fmod(deg, 360.0);
  return r < 0.0 ? r + 360.0 : r;
}

inline double clampVal(double v, double lo, double hi) {
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

inline double julianDate(const Snapshot& s) {
  const int a = (14 - s.month) / 12;
  const int y = s.year + 4800 - a;
  const int m = s.month + 12 * a - 3;
  const int jdn = s.day + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
  return jdn - 0.5 + (s.hour * 60.0 + s.minute - s.tzOffsetMin + s.second / 60.0) / 1440.0;
}

inline double displayLongitude(double deg) {
  const double rounded = std::round(deg * 10.0) / 10.0;
  if (rounded >= 360.0 || rounded == 0.0) {
    return 0.0;
  }
  return rounded;
}

inline void calculateSolar(const Snapshot& s, AstroCache& c) {
  const double t = (julianDate(s) - 2451545.0) / 36525.0;
  for (int n = 0; n < 8; ++n) {
    double v[6];
    for (int k = 0; k < 6; ++k) {
      v[k] = base[n][k] + rate[n][k] * t;
    }
    const double a = v[0];
    const double e = v[1];
    const double inc = v[2] * rad;
    const double w = (v[4] - v[5]) * rad;
    const double o = v[5] * rad;
    const double M = std::remainder(v[3] - v[4], 360.0) * rad;
    double E = M;
    for (int j = 0; j < 12; ++j) {
      E -= (E - e * std::sin(E) - M) / (1.0 - e * std::cos(E));
    }
    const double xp = a * (std::cos(E) - e);
    const double yp = a * std::sqrt(1.0 - e * e) * std::sin(E);
    const double x =
        (std::cos(w) * std::cos(o) - std::sin(w) * std::sin(o) * std::cos(inc)) * xp +
        (-std::sin(w) * std::cos(o) - std::cos(w) * std::sin(o) * std::cos(inc)) * yp;
    const double y =
        (std::cos(w) * std::sin(o) + std::sin(w) * std::cos(o) * std::cos(inc)) * xp +
        (-std::sin(w) * std::sin(o) + std::cos(w) * std::cos(o) * std::cos(inc)) * yp;
    const double z =
        (std::sin(w) * std::sin(inc)) * xp + (std::cos(w) * std::sin(inc)) * yp;
    c.planets[n] = {
        wrap360(std::atan2(y, x) / rad),
        a * (1.0 - e * std::cos(E)),
        x,
        y,
        z,
        wrap360(v[3] - v[4]),
        e,
        a,
    };
  }
  c.hasSolar = true;
}

inline void calculateMoon(const Snapshot& s, AstroCache& c) {
  const double jd = julianDate(s);
  const double T = (jd - 2451545.0) / 36525.0;
  const double Lp = 218.3164477 + 481267.88123421 * T;
  const double D = 297.8501921 + 445267.1114034 * T;
  const double M = 357.5291092 + 35999.0502909 * T;
  const double Mp = 134.9633964 + 477198.8675055 * T;
  const double F = 93.2720950 + 483202.0175233 * T;
  const double Om = (125.0445 - 1934.1363 * T) * rad;

  const double lambda = wrap360(
      Lp + 6.289 * std::sin(Mp * rad) - 1.274 * std::sin((Mp - 2.0 * D) * rad) +
      0.658 * std::sin(2.0 * D * rad) - 0.214 * std::sin(2.0 * Mp * rad) -
      0.186 * std::sin(M * rad) - 0.114 * std::sin(2.0 * F * rad));
  const double beta =
      5.128 * std::sin(F * rad) + 0.281 * std::sin((Mp + F) * rad) +
      0.278 * std::sin((Mp - F) * rad) + 0.173 * std::sin((2.0 * D - F) * rad);

  const double L0 = 280.46646 + 36000.76983 * T;
  const double C =
      (1.914602 - 0.004817 * T) * std::sin(M * rad) +
      0.019993 * std::sin(2.0 * M * rad);
  const double lambda0 = wrap360(L0 + C);
  const double elong = wrap360(lambda - lambda0);

  const double eps = (23.439291 - 0.0130042 * T) * rad;
  const double lamR = lambda * rad;
  const double betR = beta * rad;
  const double lam0R = lambda0 * rad;

  const double delta = std::asin(clampVal(
      std::sin(betR) * std::cos(eps) + std::cos(betR) * std::sin(eps) * std::sin(lamR),
      -1.0, 1.0));
  const double alpha = std::atan2(
      std::sin(lamR) * std::cos(eps) - std::tan(betR) * std::sin(eps),
      std::cos(lamR));

  const double delta0 = std::asin(clampVal(std::sin(eps) * std::sin(lam0R), -1.0, 1.0));
  const double alpha0 = std::atan2(std::sin(lam0R) * std::cos(eps), std::cos(lam0R));

  const double cosPsi = clampVal(
      std::sin(delta0) * std::sin(delta) +
          std::cos(delta0) * std::cos(delta) * std::cos(alpha0 - alpha),
      -1.0, 1.0);
  const double psi = std::acos(cosPsi);
  const double phaseAngleRad = pi - psi;
  const double brightLimbDeg = wrap360(
      std::atan2(
          std::cos(delta0) * std::sin(alpha0 - alpha),
          std::sin(delta0) * std::cos(delta) -
              std::cos(delta0) * std::sin(delta) * std::cos(alpha0 - alpha)) /
      rad);
  const double axisTiltDeg =
      std::atan2(
          -std::cos(lamR) * std::sin(eps),
          std::cos(betR) * std::cos(eps) - std::sin(betR) * std::sin(eps) * std::sin(lamR)) /
          rad +
      1.543 * std::sin(lamR - Om);
  const bool waxing = elong < 180.0;
  const double tiltFromVertDeg =
      std::remainder(brightLimbDeg - (waxing ? 270.0 : 90.0), 360.0);

  const char* phaseName = "WAN CRES";
  if (elong < 22.5 || elong >= 337.5) {
    phaseName = "NEW MOON";
  } else if (elong < 67.5) {
    phaseName = "WAX CRES";
  } else if (elong < 112.5) {
    phaseName = "FIRST QTR";
  } else if (elong < 157.5) {
    phaseName = "WAX GIBB";
  } else if (elong < 202.5) {
    phaseName = "FULL MOON";
  } else if (elong < 247.5) {
    phaseName = "WAN GIBB";
  } else if (elong < 292.5) {
    phaseName = "LAST QTR";
  }

  const double distanceKm =
      385001.0 - 20905.0 * std::cos(Mp * rad) -
      3699.0 * std::cos((2.0 * D - Mp) * rad) - 2956.0 * std::cos(2.0 * D * rad);
  const double angularDiamArcmin = (2.0 * std::asin(1737.4 / distanceKm) / rad) * 60.0;

  c.moon = {
      elong,
      0.5 * (1.0 + std::cos(phaseAngleRad)),
      (elong / 360.0) * 29.530588861,
      distanceKm,
      brightLimbDeg,
      axisTiltDeg,
      tiltFromVertDeg,
      phaseAngleRad / rad,
      beta,
      angularDiamArcmin,
      waxing,
      phaseName,
  };
  c.hasMoon = true;
}

inline void calculatePlanetDetail(const Snapshot& s, AstroCache& c, int idx) {
  if (!c.hasSolar) {
    calculateSolar(s, c);
  }
  const Planet& p = c.planets[idx];
  const Planet& e = c.planets[2];
  const double dx = p.x - e.x;
  const double dy = p.y - e.y;
  const double dz = p.z - e.z;
  const double geoDist = (idx == 2) ? 0.0 : std::sqrt(dx * dx + dy * dy + dz * dz);

  PlanetDetail det{};
  det.index = idx;
  det.helioLon = p.longitude;
  det.helioDist = p.distance;
  det.geoDist = geoDist;
  det.lightMinutes = geoDist * 8.316746397;
  det.orbitFrac = wrap360(p.meanAnomaly) / 360.0;
  det.perihelionAU = p.semiMajorAxis * (1.0 - p.eccentricity);
  det.aphelionAU = p.semiMajorAxis * (1.0 + p.eccentricity);
  det.periodDays = kPeriodDays[idx];

  if (idx == 2) {
    det.elongationDeg = 0.0;
    det.phaseAngleDeg = 0.0;
    det.illumination = 1.0;
    det.eveningStar = false;
  } else {
    const double signedElong = std::remainder(
        std::atan2(dy, dx) / rad - std::atan2(-e.y, -e.x) / rad, 360.0);
    det.elongationDeg = std::fabs(signedElong);
    det.eveningStar = signedElong > 0.0;
    const double dot = (-p.x) * (-dx) + (-p.y) * (-dy) + (-p.z) * (-dz);
    const double cosPhase = clampVal(dot / (p.distance * geoDist), -1.0, 1.0);
    const double phaseAngleRad = std::acos(cosPhase);
    det.phaseAngleDeg = phaseAngleRad / rad;
    det.illumination = 0.5 * (1.0 + std::cos(phaseAngleRad));
  }

  const double jd = julianDate(s);
  const double d = jd - 2451545.0;
  const double geoLon = std::atan2(dy, dx) / rad;

  if (idx == 4) {
    struct JMDef {
      const char* code;
      double a;
      double L0;
      double n;
    };
    constexpr JMDef defs[4] = {
        {"IO", 5.90, 106.077, 203.4889538},
        {"EU", 9.39, 175.732, 101.3747235},
        {"GA", 14.97, 120.559, 50.3176081},
        {"CA", 26.33, 84.445, 21.5710715},
    };
    for (int i = 0; i < 4; ++i) {
      const double u = (defs[i].L0 + defs[i].n * d - (geoLon + 180.0)) * rad;
      det.jMoons[i] = {defs[i].code, defs[i].a * std::sin(u), std::cos(u) > 0.0};
    }
  } else if (idx == 5) {
    const double T = d / 36525.0;
    const double ip = 28.049 * rad;
    const double Om = (169.53 + 1.396 * T) * rad;
    const double nx = std::sin(ip) * std::sin(Om);
    const double ny = -std::sin(ip) * std::cos(Om);
    const double nz = std::cos(ip);
    const double ux = -dx / geoDist;
    const double uy = -dy / geoDist;
    const double uz = -dz / geoDist;
    const double sinB = clampVal(nx * ux + ny * uy + nz * uz, -1.0, 1.0);
    det.saturnRingTiltDeg = std::asin(sinB) / rad;
    const double u = (290.9 + 22.5769768 * d - (geoLon + 180.0)) * rad;
    det.titanX = std::sin(u);
    det.titanY = std::cos(u) * sinB;
    det.titanInFront = std::cos(u) > 0.0;
  } else if (idx == 7) {
    const double u = (299.1 - 61.25726 * d - (geoLon + 180.0)) * rad;
    det.tritonX = std::sin(u);
    det.tritonY = std::cos(u) * 0.35;
    det.tritonInFront = std::cos(u) > 0.0;
  }

  c.detail[idx] = det;
  c.hasDetail[idx] = true;
}

inline void calculateSkyView(const Snapshot& s, AstroCache& c) {
  if (!c.hasSolar) {
    calculateSolar(s, c);
  }
  constexpr double rad = 3.14159265358979323846 / 180.0;
  const Planet& e = c.planets[2];
  c.sky = SkyView{};
  c.sky.sunDistAU = e.distance;
  c.sky.lightMinutes = e.distance * 8.316746397;
  c.sky.speedKmS =
      29.7846918 * std::sqrt(2.0 / e.distance - 1.0 / e.semiMajorAxis);

  const double antiSunDeg = std::atan2(-e.y, -e.x) / rad;
  int order[7] = {0, 1, 3, 4, 5, 6, 7};
  c.sky.nearestDistAU = 1e9;
  c.sky.bestElongDeg = -1.0;
  for (int i : order) {
    const Planet& p = c.planets[i];
    const double dx = p.x - e.x;
    const double dy = p.y - e.y;
    const double dz = p.z - e.z;
    const double geoDist = std::sqrt(dx * dx + dy * dy + dz * dz);
    const double signedElong =
        std::remainder(std::atan2(dy, dx) / rad - antiSunDeg, 360.0);
    c.sky.geoDistAU[i] = geoDist;
    c.sky.signedElongDeg[i] = signedElong;
    if (geoDist < c.sky.nearestDistAU) {
      c.sky.nearestDistAU = geoDist;
      c.sky.nearestIdx = i;
    }
    const double absElong = std::abs(signedElong);
    if (absElong > c.sky.bestElongDeg) {
      c.sky.bestElongDeg = absElong;
      c.sky.bestIdx = i;
      c.sky.bestEvening = signedElong >= 0.0;
    }
  }
  for (int a = 0; a < 7; ++a) {
    for (int b = a + 1; b < 7; ++b) {
      if (c.sky.geoDistAU[order[b]] < c.sky.geoDistAU[order[a]]) {
        const int tmp = order[a];
        order[a] = order[b];
        order[b] = tmp;
      }
    }
  }
  for (int r = 0; r < 7; ++r) {
    c.sky.distRank[order[r]] = r;
  }
  c.hasSky = true;
}

inline int planetIndexForPage(int page) {
  switch (page) {
    case PAGE_MERCURY:
      return 0;
    case PAGE_VENUS:
      return 1;
    case PAGE_MARS:
      return 3;
    case PAGE_JUPITER:
      return 4;
    case PAGE_SATURN:
      return 5;
    case PAGE_URANUS:
      return 6;
    case PAGE_NEPTUNE:
      return 7;
    default:
      return -1;
  }
}

inline bool ensurePageData(const Snapshot& s, AstroCache& c, int page) {
  if (page == PAGE_SYSTEM) {
    return false;
  }
  bool computed = false;
  if (page == PAGE_SOLAR_DIAL || page == PAGE_PLANET_TABLE) {
    if (!c.hasSolar) {
      calculateSolar(s, c);
      computed = true;
    }
  } else if (page == PAGE_SKY) {
    if (!c.hasSky) {
      calculateSkyView(s, c);
      computed = true;
    }
  } else if (page == PAGE_EARTH_MOON) {
    if (!c.hasMoon) {
      calculateMoon(s, c);
      computed = true;
    }
  } else {
    const int idx = planetIndexForPage(page);
    if (idx >= 0 && !c.hasDetail[idx]) {
      calculatePlanetDetail(s, c, idx);
      computed = true;
    }
  }
  return computed;
}
}  // namespace solar
