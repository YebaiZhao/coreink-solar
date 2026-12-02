#include <Arduino.h>
#include <M5Unified.h>
#include <Preferences.h>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "solar.hpp"

namespace {
Preferences settings;
constexpr uint32_t kBrowseMs=8000;
solar::Snapshot snapshot{};
solar::Snapshot clockSnapshot{};
int page=0;
uint32_t lastInteraction=0;
uint32_t lastClockPoll=0;

void message(const char* first,const char* second) {
 M5.Display.fillScreen(TFT_WHITE);M5.Display.setTextColor(TFT_BLACK,TFT_WHITE);
 M5.Display.setCursor(4,60);M5.Display.print(first);M5.Display.setCursor(4,80);M5.Display.print(second);
 M5.Display.display();M5.Display.waitDisplay();
}
bool setTimeFromSerial() {
    Serial.setTimeout(1000);
    String line = Serial.readStringUntil('\n');
    int y, mo, d, h, mi, s;
    if (sscanf(line.c_str(), "SET %d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &s) != 6)
        return false;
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
    settings.putBool("clock-set", true);
    Serial.println("TIME SET UTC+08:00");
    return true;
}
void refresh(bool initial=false) {
 const auto now=M5.Rtc.getDateTime();
 snapshot.year=now.date.year;snapshot.month=now.date.month;snapshot.day=now.date.date;
 snapshot.hour=now.time.hours;snapshot.minute=now.time.minutes;snapshot.second=now.time.seconds;
 int millivolts=0;for(int i=0;i<16;++i){millivolts+=M5.Power.getBatteryVoltage();delay(2);}
 snapshot.millivolts=millivolts/16;snapshot.battery=M5.Power.getBatteryLevel();
 solar::calculate(snapshot);
 clockSnapshot=snapshot;
 M5.Display.setEpdMode(initial?epd_mode_t::epd_quality:epd_mode_t::epd_fast);
 solar::render(M5.Display,snapshot,page);
 M5.Display.display(0,0,200,200);M5.Display.waitDisplay();
 if(initial) {
  // D67 panels need a one-time buffer transition from quality to fast.
  // Do that while opening the screen, so the first paging gesture is fast too.
  M5.Display.setEpdMode(epd_mode_t::epd_fast);
  M5.Display.display(0,0,200,200);M5.Display.waitDisplay();
 }
 Serial.printf("PAGE %d mode=%s %04d-%02d-%02d %02d:%02d:%02d +08:00 %dmV ~%d%% EAR=%.4fdeg %.6fAU\n",page+1,initial?"initial-quality":"fast",snapshot.year,snapshot.month,snapshot.day,snapshot.hour,snapshot.minute,snapshot.second,snapshot.millivolts,snapshot.battery,snapshot.planets[2].longitude,snapshot.planets[2].distance);
}
void updateClock() {
 if(millis()-lastClockPoll<100)return;
 lastClockPoll=millis();
 const auto now=M5.Rtc.getDateTime();
 if(clockSnapshot.year==now.date.year&&clockSnapshot.month==now.date.month&&clockSnapshot.day==now.date.date&&clockSnapshot.hour==now.time.hours&&clockSnapshot.minute==now.time.minutes&&clockSnapshot.second==now.time.seconds)return;
 const bool dateChanged=clockSnapshot.year!=now.date.year||clockSnapshot.month!=now.date.month||clockSnapshot.day!=now.date.date;
 clockSnapshot.year=now.date.year;clockSnapshot.month=now.date.month;clockSnapshot.day=now.date.date;
 clockSnapshot.hour=now.time.hours;clockSnapshot.minute=now.time.minutes;clockSnapshot.second=now.time.seconds;
 M5.Display.setEpdMode(epd_mode_t::epd_fast);
 if(dateChanged){solar::renderHeader(M5.Display,clockSnapshot,page,false);M5.Display.display(0,0,200,36);}
 else{solar::renderClock(M5.Display,clockSnapshot);M5.Display.display(4,3,96,16);}
 // Do not reset lastInteraction: clock ticks must never extend the browse window.
 Serial.printf("CLOCK %02d:%02d:%02d region=%s\n",clockSnapshot.hour,clockSnapshot.minute,clockSnapshot.second,dateChanged?"header":"96x16");
}
void shutdown() {
 while(digitalRead(27)==LOW)delay(10);
 // Leave an explicit retained state before the panel and main power shut down.
 M5.Display.setEpdMode(epd_mode_t::epd_fast);
 solar::renderHeader(M5.Display,clockSnapshot,page,true);
 M5.Display.display(0,0,200,36);M5.Display.waitDisplay();
 Serial.printf("SLEEP page=%d LAST=%02d:%02d:%02d; header-only fast refresh complete\n",page+1,clockSnapshot.hour,clockSnapshot.minute,clockSnapshot.second);
 ESP_ERROR_CHECK(gpio_wakeup_enable(GPIO_NUM_27,GPIO_INTR_LOW_LEVEL));
 ESP_ERROR_CHECK(esp_sleep_enable_gpio_wakeup());
 const auto now=M5.Rtc.getDateTime();tm tomorrow={};
 tomorrow.tm_year=now.date.year-1900;tomorrow.tm_mon=now.date.month-1;tomorrow.tm_mday=now.date.date+1;
 mktime(&tomorrow);
 m5::rtc_date_t next(tomorrow.tm_year+1900,tomorrow.tm_mon+1,tomorrow.tm_mday);
 Serial.printf("SHUTDOWN next %04d-%02d-%02d 00:00 +08:00\n",next.year,next.month,next.date);Serial.flush();
#ifdef STANDBY_TEST_SECONDS
 M5.Power.timerSleep(STANDBY_TEST_SECONDS);
#else
 M5.Power.timerSleep(next,m5::rtc_time_t(0,0,0));
#endif
}
}

void setup() {
 auto config=M5.config();config.clear_display=false;config.internal_spk=false;config.internal_mic=false;config.internal_imu=false;
 // Read the wake reason before clearing RTC IRQ ourselves. The default
 // M5Unified startup clears it, which would open an unnecessary browse window.
 config.disable_rtc_irq=false;
 M5.begin(config);gpio_hold_dis(GPIO_NUM_12);gpio_deep_sleep_hold_dis();
 Serial.begin(115200);M5.Display.setAutoDisplay(false);M5.Display.setEpdMode(epd_mode_t::epd_quality);
 M5.Display.setFont(&fonts::Font0);M5.Display.setTextSize(1);M5.Display.setTextDatum(top_left);
 pinMode(10,OUTPUT);digitalWrite(10,HIGH);pinMode(5,INPUT_PULLUP);pinMode(27,INPUT_PULLUP);
 Serial.println("COREINK SOLAR 1.3.1");
 if(!M5.Rtc.isEnabled()||!settings.begin("ink-standby",false)){
  message("RTC / NVS ERROR","Cannot run");M5.Power.powerOff();
 }
 const bool alarmWake=M5.Rtc.getIRQstatus();
 M5.Rtc.disableIRQ();M5.Rtc.clearIRQ();
 if(!settings.getBool("clock-set",false)||M5.Rtc.getVoltLow()||digitalRead(5)==LOW) {
  message("SET CLOCK / USB","Waiting for host");Serial.println("READY SET YYYY-MM-DD HH:MM:SS (UTC+08:00)");
  bool synced=false;uint32_t start=millis();
  while(millis()-start<120000&&!synced){if(Serial.available())synced=setTimeFromSerial();delay(10);}
  if(!synced){message("TIME NOT SET","Reconnect and reset");M5.Power.powerOff();}
 }
 settings.end();
 if(M5.Rtc.getDateTime().date.year>2050){message("MODEL ENDS IN 2050","Hold EXT to set clock");M5.Power.powerOff();}
 refresh(true);
 if(alarmWake){shutdown();return;}
 // Release boot buttons before interpreting a new paging gesture.
 while(digitalRead(37)==LOW||digitalRead(39)==LOW||digitalRead(27)==LOW)delay(10);
 M5.update();lastInteraction=millis();Serial.println("BROWSE 8s; UP / DOWN changes page");
}
void loop() {
 M5.update();
 if(M5.BtnA.wasPressed()||M5.BtnC.wasPressed()){
  page=1-page;refresh();lastInteraction=millis();
 }
 if(millis()-lastInteraction>=kBrowseMs)shutdown();
 updateClock();
 delay(10);
}
