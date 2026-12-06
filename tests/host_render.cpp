#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#define PROGMEM
#include "glcdfont.h"
#include "solar.hpp"

struct Bitmap {
  unsigned char pixels[200][200]{};
  int x = 0;
  int y = 0;
  int scale = 1;
  int fg = 0;
  int bg = 1;

  void dot(int a, int b, int color) {
    if (a >= 0 && a < 200 && b >= 0 && b < 200) {
      pixels[b][a] = color ? 1 : 0;
    }
  }

  void drawPixel(int a, int b, int color) {
    dot(a, b, color);
  }

  void fillScreen(int c) {
    for (auto& row : pixels) {
      for (auto& p : row) {
        p = c ? 1 : 0;
      }
    }
  }

  void setTextColor(int f, int b) {
    fg = f ? 1 : 0;
    bg = b ? 1 : 0;
  }

  void setTextSize(int n) { scale = n; }
  void setCursor(int a, int b) { x = a; y = b; }

  void print(const char* s) {
    assert(x >= 0 && x + int(std::strlen(s)) * 6 * scale <= 200 && y >= 0 && y + 8 * scale <= 200);
    while (*s) {
      const auto c = static_cast<unsigned char>(*s++);
      fillRect(x, y, 6 * scale, 8 * scale, bg);
      for (int col = 0; col < 5; ++col) {
        for (int row = 0; row < 8; ++row) {
          if (font[c * 5 + col] >> row & 1) {
            fillRect(x + col * scale, y + row * scale, scale, scale, fg);
          }
        }
      }
      x += 6 * scale;
    }
  }

  void fillRect(int a, int b, int w, int h, int c) {
    for (int yy = b; yy < b + h; ++yy) {
      for (int xx = a; xx < a + w; ++xx) {
        dot(xx, yy, c);
      }
    }
  }

  void drawRect(int a, int b, int w, int h, int c) {
    if (w <= 0 || h <= 0) {
      return;
    }
    drawLine(a, b, a + w - 1, b, c);
    drawLine(a, b + h - 1, a + w - 1, b + h - 1, c);
    drawLine(a, b, a, b + h - 1, c);
    drawLine(a + w - 1, b, a + w - 1, b + h - 1, c);
  }

  void drawLine(int a, int b, int c, int d, int color) {
    const int dx = std::abs(c - a);
    const int sx = a < c ? 1 : -1;
    const int dy = -std::abs(d - b);
    const int sy = b < d ? 1 : -1;
    int err = dx + dy;
    for (;;) {
      dot(a, b, color);
      if (a == c && b == d) {
        break;
      }
      const int e = 2 * err;
      if (e >= dy) {
        err += dy;
        a += sx;
      }
      if (e <= dx) {
        err += dx;
        b += sy;
      }
    }
  }

  void drawCircle(int a, int b, int r, int color) {
    for (int i = 0; i <= r * 10; ++i) {
      const double t = 2 * solar::pi * i / (r * 10);
      dot(std::lround(a + r * std::cos(t)), std::lround(b + r * std::sin(t)), color);
    }
  }

  void fillCircle(int a, int b, int r, int color) {
    for (int dy = -r; dy <= r; ++dy) {
      for (int dx = -r; dx <= r; ++dx) {
        if (dx * dx + dy * dy <= r * r) {
          dot(a + dx, b + dy, color);
        }
      }
    }
  }

  void save(const char* path) {
    std::ofstream f(path);
    f << "P1\n200 200\n";
    for (auto& row : pixels) {
      for (auto p : row) {
        f << (p ? 0 : 1) << ' ';
      }
      f << '\n';
    }
  }
};

int main() {
  assert(solar::displayLongitude(359.96) == 0.0);
  assert(!std::signbit(solar::displayLongitude(-0.01)));
  assert(std::abs(solar::displayLongitude(359.94) - 359.9) < 1e-9);
  assert(solar::displayLongitude(0.0) == 0.0);
  assert(std::abs(solar::displayLongitude(123.44) - 123.4) < 1e-9);

  assert(solar::pageRefreshHours(solar::PAGE_JUPITER) == 3);
  assert(solar::pageRefreshHours(solar::PAGE_EARTH_MOON) == 6);
  assert(solar::pageRefreshHours(solar::PAGE_NEPTUNE) == 6);
  assert(solar::pageRefreshHours(solar::PAGE_SOLAR_DIAL) == 24);
  assert(solar::pageRefreshHours(solar::PAGE_SATURN) == 24);
  assert(solar::pageRefreshHours(solar::PAGE_SYSTEM) == 24);

  {
    auto w = solar::nextPageWake(2026, 12, 6, 0, 0, 2, solar::PAGE_JUPITER);
    assert(w.year == 2026 && w.month == 12 && w.day == 6 && w.hour == 3 && w.minute == 0);
    w = solar::nextPageWake(2026, 12, 31, 21, 0, 2, solar::PAGE_JUPITER);
    assert(w.year == 2027 && w.month == 1 && w.day == 1 && w.hour == 0 && w.minute == 0);
    w = solar::nextPageWake(2026, 12, 6, 2, 59, 56, solar::PAGE_JUPITER);
    assert(w.year == 2026 && w.month == 12 && w.day == 6 && w.hour == 6 && w.minute == 0);

    w = solar::nextPageWake(2026, 12, 6, 5, 30, 0, solar::PAGE_EARTH_MOON);
    assert(w.year == 2026 && w.month == 12 && w.day == 6 && w.hour == 6 && w.minute == 0);
    w = solar::nextPageWake(2026, 12, 6, 6, 0, 0, solar::PAGE_NEPTUNE);
    assert(w.year == 2026 && w.month == 12 && w.day == 6 && w.hour == 12 && w.minute == 0);
    w = solar::nextPageWake(2026, 12, 6, 18, 0, 1, solar::PAGE_EARTH_MOON);
    assert(w.year == 2026 && w.month == 12 && w.day == 7 && w.hour == 0 && w.minute == 0);

    w = solar::nextPageWake(2026, 12, 6, 0, 0, 3, solar::PAGE_SOLAR_DIAL);
    assert(w.year == 2026 && w.month == 12 && w.day == 7 && w.hour == 0 && w.minute == 0);
    w = solar::nextPageWake(2028, 2, 28, 23, 0, 0, solar::PAGE_SATURN);
    assert(w.year == 2028 && w.month == 2 && w.day == 29 && w.hour == 0 && w.minute == 0);
    w = solar::nextPageWake(2028, 2, 29, 23, 0, 0, solar::PAGE_SYSTEM);
    assert(w.year == 2028 && w.month == 3 && w.day == 1 && w.hour == 0 && w.minute == 0);
  }

  solar::Snapshot s{};
  s.year = 2026;
  s.month = 12;
  s.day = 2;
  s.battery = 61;
  s.millivolts = 3800;
  s.hour = 11;
  s.minute = 6;
  s.second = 16;
  s.charging = false;
  s.sys = {"1.5.0", "2026-12-06", "ESP32-PICO-D4", 240, 4, 248, false, false};

  assert(std::abs(solar::julianDate(s) - 2461376.629351852) < 1e-8);

  // Equivalent instants across arbitrary timezones map to the same Julian Date.
  auto sUtc = s;
  sUtc.hour = 3;
  sUtc.tzOffsetMin = 0;
  assert(std::abs(solar::julianDate(sUtc) - solar::julianDate(s)) < 1e-8);

  auto sEst = s;
  sEst.day = 1;
  sEst.hour = 22;
  sEst.tzOffsetMin = -300;
  assert(std::abs(solar::julianDate(sEst) - solar::julianDate(s)) < 1e-8);

  auto sIst = s;
  sIst.hour = 8;
  sIst.minute = 36;
  sIst.tzOffsetMin = 330;
  assert(std::abs(solar::julianDate(sIst) - solar::julianDate(s)) < 1e-8);

  // Lazy calculation invariants on fresh AstroCache.
  solar::AstroCache lazy{};
  assert(!solar::ensurePageData(s, lazy, solar::PAGE_SYSTEM));
  assert(!lazy.hasSolar && !lazy.hasSky && !lazy.hasMoon);
  for (bool flag : lazy.hasDetail) {
    assert(!flag);
  }

  assert(solar::ensurePageData(s, lazy, solar::PAGE_SOLAR_DIAL));
  assert(lazy.hasSolar && !lazy.hasSky && !lazy.hasMoon);
  for (bool flag : lazy.hasDetail) {
    assert(!flag);
  }
  assert(!solar::ensurePageData(s, lazy, solar::PAGE_PLANET_TABLE));

  assert(solar::ensurePageData(s, lazy, solar::PAGE_SKY));
  assert(lazy.hasSky && !lazy.hasMoon);
  assert(lazy.sky.speedKmS > 29.0 && lazy.sky.speedKmS < 30.6);
  assert(lazy.sky.nearestIdx != 2 && lazy.sky.bestIdx != 2);
  assert(lazy.sky.bestElongDeg >= 0.0 && lazy.sky.bestElongDeg <= 180.0);
  assert(std::abs(lazy.sky.geoDistAU[lazy.sky.nearestIdx] -
                  lazy.sky.nearestDistAU) < 1e-12);

  assert(solar::ensurePageData(s, lazy, solar::PAGE_EARTH_MOON));
  assert(lazy.hasMoon && !lazy.hasDetail[2] && !lazy.hasDetail[4] && !lazy.hasDetail[5]);
  assert(solar::ensurePageData(s, lazy, solar::PAGE_MARS));
  assert(lazy.hasDetail[3]);

  assert(solar::ensurePageData(s, lazy, solar::PAGE_JUPITER));
  assert(lazy.hasDetail[4] && !lazy.hasDetail[5]);

  // Astronomical sanity checks.
  assert(lazy.moon.ageDays > 21.0 && lazy.moon.ageDays < 24.0);
  assert(!lazy.moon.waxing);
  assert(lazy.moon.illumination > 0.30 && lazy.moon.illumination < 0.60);
  assert(lazy.moon.brightLimbDeg >= 0.0 && lazy.moon.brightLimbDeg < 360.0);
  assert(std::fabs(lazy.moon.axisTiltDeg) <= 26.0);
  assert(std::fabs(lazy.moon.tiltFromVertDeg) <= 35.0);
  assert(lazy.moon.angularDiamArcmin > 29.0 && lazy.moon.angularDiamArcmin < 34.0);
  assert(std::fabs(lazy.moon.eclipticLatDeg) <= 5.5);

  for (const auto& jm : lazy.detail[4].jMoons) {
    assert(jm.xRj >= -27.0 && jm.xRj <= 27.0);
  }

  assert(solar::ensurePageData(s, lazy, solar::PAGE_SATURN));
  assert(lazy.detail[5].saturnRingTiltDeg > -15.0 && lazy.detail[5].saturnRingTiltDeg < -3.0);

  assert(solar::ensurePageData(s, lazy, solar::PAGE_NEPTUNE));
  assert(lazy.detail[7].tritonX >= -1.0 && lazy.detail[7].tritonX <= 1.0);
  assert(lazy.detail[7].tritonY >= -0.5 && lazy.detail[7].tritonY <= 0.5);

  solar::Snapshot sat2017 = s;
  sat2017.year = 2017;
  sat2017.month = 7;
  sat2017.day = 1;
  solar::AstroCache cache2017{};
  solar::ensurePageData(sat2017, cache2017, solar::PAGE_SATURN);
  assert(cache2017.detail[5].saturnRingTiltDeg > 22.0 &&
         cache2017.detail[5].saturnRingTiltDeg < 29.0);

  // Full 11-page calculation + output of baseline planetary ephemeris.
  solar::AstroCache c{};
  solar::calculateSolar(s, c);
  std::cout << std::setprecision(12);
  for (auto q : c.planets) {
    std::cout << q.longitude << ' ' << q.distance << '\n';
  }

  const char* previewNames[solar::kPageCount] = {
      "dist/previews/home.pbm",
      "dist/previews/sky.pbm",
      "dist/previews/data.pbm",
      "dist/previews/mercury.pbm",
      "dist/previews/venus.pbm",
      "dist/previews/earth-moon.pbm",
      "dist/previews/mars.pbm",
      "dist/previews/jupiter.pbm",
      "dist/previews/saturn.pbm",
      "dist/previews/uranus.pbm",
      "dist/previews/neptune.pbm",
      "dist/previews/system.pbm",
  };

  Bitmap b;
  for (int page = 0; page < solar::kPageCount; ++page) {
    solar::ensurePageData(s, c, page);
    solar::render(b, s, c, page);
    b.save(previewNames[page]);

    unsigned char beforeTick[200][200];
    std::memcpy(beforeTick, b.pixels, sizeof(beforeTick));
    auto tick = s;
    tick.minute = 7;
    solar::renderClock(b, tick);
    int changed = 0;
    for (int y = 0; y < 200; ++y) {
      for (int x = 0; x < 200; ++x) {
        if (beforeTick[y][x] != b.pixels[y][x]) {
          ++changed;
          assert(x >= 165 && x < 197 && y >= 2 && y < 12);
        }
      }
    }
    assert(changed > 0);

    solar::render(b, s, c, page);
    unsigned char awake[200][200];
    std::memcpy(awake, b.pixels, sizeof(awake));
    solar::renderHeader(b, s, page, true);
    solar::renderFooter(b, s, page, true);
    for (int y = 29; y < 184; ++y) {
      for (int x = 0; x < 200; ++x) {
        assert(awake[y][x] == b.pixels[y][x]);
      }
    }

    Bitmap singleSleep;
    solar::render(singleSleep, s, c, page, true);
    assert(std::memcmp(singleSleep.pixels, b.pixels, sizeof(b.pixels)) == 0);

    if (page == solar::PAGE_SOLAR_DIAL) {
      b.save("dist/previews/home-sleep.pbm");
    } else if (page == solar::PAGE_SKY) {
      b.save("dist/previews/sky-sleep.pbm");
    } else if (page == solar::PAGE_PLANET_TABLE) {
      b.save("dist/previews/data-sleep.pbm");
    } else if (page == solar::PAGE_EARTH_MOON) {
      b.save("dist/previews/earth-moon-sleep.pbm");
    } else if (page == solar::PAGE_SATURN) {
      b.save("dist/previews/saturn-sleep.pbm");
    }
  }

  for (bool chg : {false, true}) {
    s.charging = chg;
    for (int battery : {0, 9, 61, 100}) {
      s.battery = battery;
      for (int page = 0; page < solar::kPageCount; ++page) {
        solar::renderHeader(b, s, page, false);
        solar::renderHeader(b, s, page, true);
        solar::renderFooter(b, s, page, false);
        solar::renderFooter(b, s, page, false, true);
        solar::renderFooter(b, s, page, true);
      }
    }
  }
  s.charging = false;

  for (int page = 0; page < solar::PAGE_SYSTEM; ++page) {
    solar::renderHelp(b, s, page);
    unsigned char beforeTick[200][200];
    std::memcpy(beforeTick, b.pixels, sizeof(beforeTick));
    auto tick = s;
    tick.minute = 7;
    solar::renderClock(b, tick);
    for (int y = 0; y < 200; ++y) {
      for (int x = 0; x < 200; ++x) {
        if (beforeTick[y][x] != b.pixels[y][x]) {
          assert(x >= 165 && x < 197 && y >= 2 && y < 12);
        }
      }
    }
    if (page == solar::PAGE_SOLAR_DIAL) {
      b.save("dist/previews/about.pbm");
    } else if (page == solar::PAGE_SKY) {
      b.save("dist/previews/sky-help.pbm");
    } else if (page == solar::PAGE_EARTH_MOON) {
      b.save("dist/previews/moon-help.pbm");
    } else if (page == solar::PAGE_SATURN) {
      b.save("dist/previews/saturn-help.pbm");
    }
  }

  // Test full Chinese (ZLabs Pixel 12px) UI, clock region, sleep body, and overlays.
  s.battery = 61;
  auto sZh = s;
  sZh.lang = solar::LANG_ZH;
  for (int page = 0; page < solar::kPageCount; ++page) {
    solar::ensurePageData(sZh, c, page);
    solar::render(b, sZh, c, page);
    if (page == solar::PAGE_SOLAR_DIAL) {
      b.save("dist/previews/zh-home.pbm");
    } else if (page == solar::PAGE_SKY) {
      b.save("dist/previews/zh-sky.pbm");
    } else if (page == solar::PAGE_PLANET_TABLE) {
      b.save("dist/previews/zh-data.pbm");
    } else if (page == solar::PAGE_MERCURY) {
      b.save("dist/previews/zh-mercury.pbm");
    } else if (page == solar::PAGE_VENUS) {
      b.save("dist/previews/zh-venus.pbm");
    } else if (page == solar::PAGE_EARTH_MOON) {
      b.save("dist/previews/zh-earth-moon.pbm");
    } else if (page == solar::PAGE_MARS) {
      b.save("dist/previews/zh-mars.pbm");
    } else if (page == solar::PAGE_SATURN) {
      b.save("dist/previews/zh-saturn.pbm");
    } else if (page == solar::PAGE_SYSTEM) {
      b.save("dist/previews/zh-system.pbm");
    }

    unsigned char beforeTick[200][200];
    std::memcpy(beforeTick, b.pixels, sizeof(beforeTick));
    auto tick = sZh;
    tick.minute = 7;
    solar::renderClock(b, tick);
    for (int y = 0; y < 200; ++y) {
      for (int x = 0; x < 200; ++x) {
        if (beforeTick[y][x] != b.pixels[y][x]) {
          assert(x >= 165 && x < 197 && y >= 2 && y < 12);
        }
      }
    }

    unsigned char awake[200][200];
    std::memcpy(awake, b.pixels, sizeof(awake));
    solar::renderHeader(b, sZh, page, true);
    solar::renderFooter(b, sZh, page, true);
    for (int y = 29; y < 184; ++y) {
      for (int x = 0; x < 200; ++x) {
        assert(awake[y][x] == b.pixels[y][x]);
      }
    }
    if (page == solar::PAGE_SOLAR_DIAL) {
      b.save("dist/previews/zh-home-sleep.pbm");
    } else if (page == solar::PAGE_SKY) {
      b.save("dist/previews/zh-sky-sleep.pbm");
    }
  }
  for (int page = 0; page < solar::PAGE_SYSTEM; ++page) {
    solar::renderHelp(b, sZh, page);
    if (page == solar::PAGE_SOLAR_DIAL) {
      b.save("dist/previews/zh-about.pbm");
    } else if (page == solar::PAGE_SKY) {
      b.save("dist/previews/zh-sky-help.pbm");
    }
  }

  // Verify System and About overlay text bounds across positive, negative, zero, and half-hour UTC offsets.
  solar::AstroCache dummyCache{};
  for (uint8_t lang : {solar::LANG_EN, solar::LANG_ZH}) {
    for (int tzMin : {-300, 0, 330, 840}) {
      auto tzSample = s;
      tzSample.lang = lang;
      tzSample.tzOffsetMin = tzMin;
      solar::render(b, tzSample, dummyCache, solar::PAGE_SYSTEM);
      solar::renderHelp(b, tzSample, solar::PAGE_SOLAR_DIAL);
    }
  }

  // Render additional lunar phases to verify tilt, maria orientation, and relief.
  struct MoonSample {
    int day;
    const char* path;
  };
  constexpr MoonSample moonSamples[3] = {
      {14, "dist/previews/moon-wax-cres.pbm"},
      {17, "dist/previews/moon-first-qtr.pbm"},
      {24, "dist/previews/moon-full.pbm"},
  };
  for (const auto& ms : moonSamples) {
    auto sample = s;
    sample.day = ms.day;
    sample.battery = 61;
    solar::AstroCache mc{};
    solar::ensurePageData(sample, mc, solar::PAGE_EARTH_MOON);
    solar::render(b, sample, mc, solar::PAGE_EARTH_MOON);
    b.save(ms.path);
  }

  // Check all 11 pages across year/month transitions and full battery.
  for (auto year : {2026, 2028, 2050}) {
    for (int month = 1; month <= 12; ++month) {
      s.year = year;
      s.month = month;
      s.day = 1;
      s.battery = 100;
      c.invalidate();
      for (int page = 0; page < solar::kPageCount; ++page) {
        solar::ensurePageData(s, c, page);
        if (page == 0) {
          for (auto q : c.planets) {
            assert(q.longitude >= 0 && q.longitude < 360 && q.distance > 0);
          }
        }
        for (uint8_t lang : {solar::LANG_EN, solar::LANG_ZH}) {
          s.lang = lang;
          solar::render(b, s, c, page);
          solar::renderHeader(b, s, page, true);
          solar::renderFooter(b, s, page, true);
        }
      }
      s.lang = solar::LANG_EN;
    }
  }
}
