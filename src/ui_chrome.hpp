#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include "cn_font.hpp"
#include "ephemeris.hpp"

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

inline void formatUtcOffset(int tzOffsetMin, char* buf, size_t size) {
  const char sign = tzOffsetMin < 0 ? '-' : '+';
  const int absMin = tzOffsetMin < 0 ? -tzOffsetMin : tzOffsetMin;
  std::snprintf(buf, size, "%c%02d:%02d", sign, absMin / 60, absMin % 60);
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

}  // namespace solar
