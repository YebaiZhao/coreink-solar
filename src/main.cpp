#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "solar.hpp"

#ifndef COREINK_SOLAR_VERSION
#define COREINK_SOLAR_VERSION "dev"
#endif

#ifndef COREINK_BUILD_DATE
#define COREINK_BUILD_DATE __DATE__
#endif

namespace {
Preferences settings;
constexpr uint32_t kBrowseMs = 30000;
solar::Snapshot snapshot{};
solar::Snapshot clockSnapshot{};
solar::AstroCache astroCache{};
int page = solar::PAGE_SOLAR_DIAL;
int savedPage = solar::PAGE_SOLAR_DIAL;
bool showingHelp = false;
uint32_t lastInteraction = 0;
uint32_t lastClockPoll = 0;

int batteryPercent(int millivolts) {
  const int level = (millivolts - 3300) * 100 / 800;
  if (level < 0) {
    return 0;
  }
  if (level > 100) {
    return 100;
  }
  return level;
}

void message(const char* first, const char* second) {
  M5.Display.fillScreen(TFT_WHITE);
  M5.Display.setTextColor(TFT_BLACK, TFT_WHITE);
  M5.Display.setCursor(4, 60);
  M5.Display.print(first);
  M5.Display.setCursor(4, 80);
  M5.Display.print(second);
  M5.Display.display();
  M5.Display.waitDisplay();
}

bool setTimeFromSerial() {
  Serial.setTimeout(1000);
  String line = Serial.readStringUntil('\n');
  int y, mo, d, h, mi, s;
  int consumed = 0;
  if (sscanf(line.c_str(), "SET %d-%d-%d %d:%d:%d%n", &y, &mo, &d, &h, &mi, &s, &consumed) != 6) {
    return false;
  }
  int parsedTzMin = snapshot.tzOffsetMin;
  const char* rest = line.c_str() + consumed;
  while (*rest == ' ' || *rest == '\t' || *rest == '\r') {
    ++rest;
  }
  if (*rest != '\0') {
    if (*rest == 'Z' || *rest == 'z') {
      parsedTzMin = 0;
      ++rest;
    } else if ((*rest == '+' || *rest == '-') && rest[1] >= '0' && rest[1] <= '9') {
      const int sign = (*rest == '-') ? -1 : 1;
      int tzh = 0, tzm = 0;
      int tzConsumed = 0;
      if (sscanf(rest + 1, "%2d:%2d%n", &tzh, &tzm, &tzConsumed) != 2 ||
          tzh < 0 || tzm < 0 || tzm > 59) {
        Serial.println("ERROR invalid timezone");
        return false;
      }
      parsedTzMin = sign * (tzh * 60 + tzm);
      if (parsedTzMin < -720 || parsedTzMin > 840) {
        Serial.println("ERROR invalid timezone");
        return false;
      }
      rest += 1 + tzConsumed;
    } else {
      Serial.println("ERROR invalid timezone");
      return false;
    }
    while (*rest == ' ' || *rest == '\t' || *rest == '\r') {
      ++rest;
    }
    if (*rest != '\0') {
      Serial.println("ERROR invalid command");
      return false;
    }
  }
  tm value = {};
  value.tm_year = y - 1900;
  value.tm_mon = mo - 1;
  value.tm_mday = d;
  value.tm_hour = h;
  value.tm_min = mi;
  value.tm_sec = s;
  // Normalize and compare so invalid host-supplied dates are rejected.
  tm normalized = value;
  mktime(&normalized);
  if (y < 2026 || y > 2050 || normalized.tm_year != value.tm_year ||
      normalized.tm_mon != value.tm_mon || normalized.tm_mday != d ||
      h < 0 || h > 23 || mi < 0 || mi > 59 || s < 0 || s > 59) {
    Serial.println("ERROR invalid date/time");
    return false;
  }
  value.tm_wday = normalized.tm_wday;
  M5.Rtc.setDateTime(&value);
  snapshot.tzOffsetMin = parsedTzMin;
  settings.putShort("tz-min", static_cast<int16_t>(parsedTzMin));
  settings.putBool("clock-set", true);
  char tz[8];
  solar::formatUtcOffset(parsedTzMin, tz, sizeof(tz));
  Serial.printf("TIME SET UTC%s\n", tz);
  return true;
}

bool isSsd1681D67() {
  // Panel_GDEW0154D67 (SSD1681) uses active-HIGH BUSY (LOW when idle);
  // Panel_GDEW0154M09 (UC8151D) uses active-LOW BUSY (HIGH when idle).
  const auto* panel = M5.Display.panel();
  if (!panel) {
    return false;
  }
  const int busyPin = panel->config().pin_busy;
  return busyPin >= 0 && !M5.Display.displayBusy() && digitalRead(busyPin) == LOW;
}

void setD67BorderWaveform(uint8_t value) {
  M5.Display.waitDisplay();
  if (!isSsd1681D67()) {
    return;
  }
  M5.Display.startWrite();
  M5.Display.writeCommand(0x3C);
  M5.Display.writeData(value);
  M5.Display.endWrite();
}

void refresh(bool initial = false, bool forSleep = false) {
  const auto now = M5.Rtc.getDateTime();
  snapshot.year = now.date.year;
  snapshot.month = now.date.month;
  snapshot.day = now.date.date;
  snapshot.hour = now.time.hours;
  snapshot.minute = now.time.minutes;
  snapshot.second = now.time.seconds;

  if (initial) {
    int millivolts = 0;
    for (int i = 0; i < 16; ++i) {
      millivolts += M5.Power.getBatteryVoltage();
      delay(2);
    }
    snapshot.millivolts = millivolts / 16;
    snapshot.battery = batteryPercent(snapshot.millivolts);
    astroCache.invalidate();
    setD67BorderWaveform(0x05);
  }

  const bool calculated =
      showingHelp ? false : solar::ensurePageData(snapshot, astroCache, page);
  clockSnapshot = snapshot;

  M5.Display.setEpdMode(initial ? epd_mode_t::epd_quality : epd_mode_t::epd_fast);
  const uint32_t renderStartMs = millis();
  M5.Display.startWrite();
  if (showingHelp) {
    solar::renderHelp(M5.Display, snapshot, page);
  } else {
    solar::render(M5.Display, snapshot, astroCache, page, forSleep);
  }
  M5.Display.endWrite();
  const uint32_t renderMs = millis() - renderStartMs;
  M5.Display.display(0, 0, 200, 200);
  M5.Display.waitDisplay();
  if (initial && !forSleep) {
    // On SSD1681 (D67), tie border VBD to VCOM (0V differential) before entering
    // epd_fast so subsequent Mode 2 refreshes do not drift the white border gray.
    setD67BorderWaveform(0x80);

    // D67 panels need a one-time buffer transition from quality to fast.
    // Do that while opening the screen, so the first paging gesture is fast too.
    M5.Display.setEpdMode(epd_mode_t::epd_fast);
    M5.Display.display(0, 0, 200, 200);
    M5.Display.waitDisplay();
  }
  char tz[8];
  solar::formatUtcOffset(snapshot.tzOffsetMin, tz, sizeof(tz));
  Serial.printf(
      "PAGE %d (%s) mode=%s calc=%s render=%lums %04d-%02d-%02d %02d:%02d:%02d %s %dmV ~%d%%\n",
      page + 1, solar::pageTitle(page),
      forSleep ? "alarm-quality" : (initial ? "initial-quality" : "fast"),
      calculated ? "yes" : "cached",
      static_cast<unsigned long>(renderMs),
      snapshot.year, snapshot.month, snapshot.day,
      snapshot.hour, snapshot.minute, snapshot.second,
      tz, snapshot.millivolts, snapshot.battery);
}

void updateClock() {
  if (millis() - lastClockPoll < 500) {
    return;
  }
  lastClockPoll = millis();
  const auto now = M5.Rtc.getDateTime();
  if (clockSnapshot.year == now.date.year &&
      clockSnapshot.month == now.date.month &&
      clockSnapshot.day == now.date.date &&
      clockSnapshot.hour == now.time.hours &&
      clockSnapshot.minute == now.time.minutes) {
    return;
  }
  const bool dateChanged =
      clockSnapshot.year != now.date.year ||
      clockSnapshot.month != now.date.month ||
      clockSnapshot.day != now.date.date;
  clockSnapshot.year = now.date.year;
  clockSnapshot.month = now.date.month;
  clockSnapshot.day = now.date.date;
  clockSnapshot.hour = now.time.hours;
  clockSnapshot.minute = now.time.minutes;
  clockSnapshot.second = now.time.seconds;

  M5.Display.setEpdMode(epd_mode_t::epd_fast);
  M5.Display.startWrite();
  if (dateChanged) {
    solar::renderHeader(M5.Display, clockSnapshot, page, false, showingHelp);
    M5.Display.endWrite();
    M5.Display.display(0, 0, 200, 29);
  } else {
    solar::renderClock(M5.Display, clockSnapshot);
    M5.Display.endWrite();
    M5.Display.display(165, 2, 32, 10);
  }
  // Do not reset lastInteraction: clock ticks must never extend the browse window.
  Serial.printf(
      "CLOCK %02d:%02d region=%s\n",
      clockSnapshot.hour, clockSnapshot.minute,
      dateChanged ? "header" : "165x2+32x10");
}

void shutdown(bool alreadySleeping = false) {
  while (digitalRead(27) == LOW) {
    delay(10);
  }
  if (!alreadySleeping) {
    // Leave an explicit retained state before the panel and main power shut down.
    M5.Display.setEpdMode(epd_mode_t::epd_fast);
    if (showingHelp) {
      showingHelp = false;
      solar::ensurePageData(snapshot, astroCache, page);
      M5.Display.startWrite();
      solar::render(M5.Display, snapshot, astroCache, page, true);
      M5.Display.endWrite();
      M5.Display.display(0, 0, 200, 200);
    } else {
      M5.Display.startWrite();
      solar::renderHeader(M5.Display, clockSnapshot, page, true);
      solar::renderFooter(M5.Display, snapshot, page, true);
      M5.Display.endWrite();
      M5.Display.display(0, 0, 200, 29);
      M5.Display.display(0, 184, 200, 16);
    }
    M5.Display.waitDisplay();
    Serial.printf(
        "SLEEP page=%d LAST=%02d:%02d:%02d; chrome-only fast refresh complete\n",
        page + 1, clockSnapshot.hour, clockSnapshot.minute, clockSnapshot.second);
  } else {
    Serial.printf(
        "SLEEP page=%d LAST=%02d:%02d:%02d; alarm-quality sleep render complete\n",
        page + 1, clockSnapshot.hour, clockSnapshot.minute, clockSnapshot.second);
  }

  if (page != savedPage && settings.begin("ink-standby", false)) {
    settings.putUChar("page", static_cast<uint8_t>(page));
    settings.end();
    savedPage = page;
  }

  ESP_ERROR_CHECK(gpio_wakeup_enable(GPIO_NUM_27, GPIO_INTR_LOW_LEVEL));
  ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());

  // Power down the EPD analog HV booster cleanly and wait for BUSY to clear
  // before timerSleep() cuts power.
  M5.Display.powerSaveOn();
  for (int i = 0; i < 20; ++i) {
    if (M5.Display.displayBusy()) {
      break;
    }
    delay(1);
  }
  M5.Display.waitDisplay();
  delay(100);

  const auto now = M5.Rtc.getDateTime();
  const auto wake = solar::nextPageWake(
      now.date.year, now.date.month, now.date.date,
      now.time.hours, now.time.minutes, now.time.seconds, page);
  char tz[8];
  solar::formatUtcOffset(snapshot.tzOffsetMin, tz, sizeof(tz));
  Serial.printf("SHUTDOWN next %04d-%02d-%02d %02d:%02d %s (%dh)\n",
                wake.year, wake.month, wake.day, wake.hour, wake.minute,
                tz, solar::pageRefreshHours(page));
  Serial.flush();

#ifdef STANDBY_TEST_SECONDS
  M5.Power.timerSleep(STANDBY_TEST_SECONDS);
#else
  M5.Power.timerSleep(m5::rtc_date_t(wake.year, wake.month, wake.day),
                      m5::rtc_time_t(wake.hour, wake.minute, 0));
#endif
}
}  // namespace

void setup() {
  auto config = M5.config();
  config.clear_display = false;
  config.internal_spk = false;
  config.internal_mic = false;
  config.internal_imu = false;
  // Read the wake reason before clearing RTC IRQ ourselves. The default
  // M5Unified startup clears it, which would open an unnecessary browse window.
  config.disable_rtc_irq = false;
  M5.begin(config);
  gpio_hold_dis(GPIO_NUM_12);
  gpio_deep_sleep_hold_dis();

  Serial.begin(115200);
  M5.Display.setAutoDisplay(false);
  M5.Display.setEpdMode(epd_mode_t::epd_quality);
  M5.Display.setFont(&fonts::Font0);
  M5.Display.setTextSize(1);
  M5.Display.setTextDatum(top_left);
  pinMode(10, OUTPUT);
  digitalWrite(10, HIGH);
  pinMode(5, INPUT_PULLUP);
  pinMode(27, INPUT_PULLUP);
  Serial.println("COREINK SOLAR " COREINK_SOLAR_VERSION);

  if (!M5.Rtc.isEnabled() || !settings.begin("ink-standby", false)) {
    message("RTC / NVS ERROR", "Cannot run");
    M5.Power.powerOff();
  }
  const int16_t storedTz = settings.getShort("tz-min", solar::kDefaultTzOffsetMin);
  snapshot.tzOffsetMin =
      (storedTz >= -720 && storedTz <= 840) ? storedTz : solar::kDefaultTzOffsetMin;
  const bool alarmWake = M5.Rtc.getIRQstatus();
  M5.Rtc.disableIRQ();
  M5.Rtc.clearIRQ();
  if (!settings.getBool("clock-set", false) || M5.Rtc.getVoltLow() || digitalRead(5) == LOW) {
    message("SET CLOCK / USB", "Waiting for host");
    Serial.println("READY SET YYYY-MM-DD HH:MM:SS [+HH:MM|-HH:MM|Z]");
    bool synced = false;
    uint32_t start = millis();
    while (millis() - start < 120000 && !synced) {
      if (Serial.available()) {
        synced = setTimeFromSerial();
      }
      delay(10);
    }
    if (!synced) {
      message("TIME NOT SET", "Reconnect and reset");
      M5.Power.powerOff();
    }
  }
  const uint8_t storedPage = settings.getUChar("page", solar::PAGE_SOLAR_DIAL);
  savedPage = (storedPage < solar::kPageCount)
                  ? static_cast<int>(storedPage)
                  : solar::PAGE_SOLAR_DIAL;
  page = savedPage;
  const uint8_t storedLang = settings.getUChar("lang", solar::LANG_EN);
  snapshot.lang = (storedLang <= solar::LANG_ZH) ? storedLang : solar::LANG_EN;
  settings.end();
  if (M5.Rtc.getDateTime().date.year > 2050) {
    message("MODEL ENDS IN 2050", "Hold EXT to set clock");
    M5.Power.powerOff();
  }

  snapshot.charging = false;
  snapshot.sys.version = COREINK_SOLAR_VERSION;
  snapshot.sys.buildDate = COREINK_BUILD_DATE;
  snapshot.sys.chipModel = ESP.getChipModel();
  snapshot.sys.cpuMHz = static_cast<int>(ESP.getCpuFreqMHz());
  snapshot.sys.flashMB = static_cast<int>(ESP.getFlashChipSize() / (1024 * 1024));
  snapshot.sys.freeHeapKB = static_cast<int>(ESP.getFreeHeap() / 1024);
  snapshot.sys.alarmWake = alarmWake;
  snapshot.sys.hasChargeDetect = false;

  refresh(true, alarmWake);
  if (alarmWake) {
    shutdown(true);
    return;
  }
  // Release boot buttons before interpreting a new paging or sleep gesture.
  while (digitalRead(37) == LOW || digitalRead(38) == LOW ||
         digitalRead(39) == LOW || digitalRead(27) == LOW) {
    delay(10);
  }
  M5.update();
  lastInteraction = millis();
  Serial.println("BROWSE 30s; UP/DOWN pages, MID about/info/lang, PWR sleep");
}

void loop() {
  M5.update();
  if (M5.BtnA.wasPressed()) {
    showingHelp = false;
    page = (page + solar::kPageCount - 1) % solar::kPageCount;
    refresh();
    lastInteraction = millis();
  } else if (M5.BtnC.wasPressed()) {
    showingHelp = false;
    page = (page + 1) % solar::kPageCount;
    refresh();
    lastInteraction = millis();
  } else if (M5.BtnB.wasPressed()) {
    if (page == solar::PAGE_SYSTEM) {
      showingHelp = false;
      snapshot.lang =
          (snapshot.lang == solar::LANG_EN) ? solar::LANG_ZH : solar::LANG_EN;
      if (settings.begin("ink-standby", false)) {
        settings.putUChar("lang", snapshot.lang);
        settings.end();
      }
    } else {
      showingHelp = !showingHelp;
    }
    refresh();
    lastInteraction = millis();
  }
  if (digitalRead(27) == LOW) {
    delay(30);
    if (digitalRead(27) == LOW) {
      shutdown();
    }
  }
  if (millis() - lastInteraction >= kBrowseMs) {
    shutdown();
  }
  updateClock();
  delay(10);
}
