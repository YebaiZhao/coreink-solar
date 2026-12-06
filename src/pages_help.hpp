#pragma once
#include "ui_chrome.hpp"

namespace solar {

template <class Display>
void drawSolarEmblem(Display& d, int cx, int cy) {
  d.fillCircle(cx, cy, 3, kBlack);
  d.drawCircle(cx, cy, 8, kBlack);
  d.drawCircle(cx, cy, 13, kBlack);
  d.fillCircle(cx + 6, cy - 5, 2, kBlack);
  d.fillCircle(cx - 10, cy + 8, 2, kBlack);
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

}  // namespace solar
