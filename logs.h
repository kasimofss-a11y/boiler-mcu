#pragma once
#include <Arduino.h>
#include <SD.h>
#include <RTClib.h>
#include "config.h"
#include "menu.h"
#include "state_machine.h"

extern RTC_DS3231 rtc;

inline void logEvent(const char* type, const char* detail) {
  File f = SD.open("EVENTS.CSV", FILE_WRITE);
  if (!f) return;
  DateTime now = rtc.now();
  char buf[96];
  snprintf(buf, sizeof(buf), "%02d-%02d-%04d;%02d:%02d:%02d;%s;%s\r\n",
           now.day(), now.month(), now.year(),
           now.hour(), now.minute(), now.second(), type, detail);
  f.print(buf);
  f.close();
}

inline void logStatus() {
  DateTime now = rtc.now();
  char name[32];
  snprintf(name, sizeof(name), "LOG_%02d-%02d-%04d.CSV", now.day(), now.month(), now.year());
  File f = SD.open(name, FILE_WRITE);
  if (!f) return;
  char buf[160];
  snprintf(buf, sizeof(buf),
           "%02d-%02d-%04d;%02d:%02d:%02d;%d;%.3f;%.3f;%.1f;%.3f;%.0f;%.0f;%.0f;%.0f;%.0f\r\n",
           now.day(), now.month(), now.year(),
           now.hour(), now.minute(), now.second(),
           (int)g_ctx.state, g_ctx.gasVal, g_ctx.airVal, g_ctx.adrVal,
           g_ctx.steamVal, g_ctx.waterPct, g_ctx.wtVal, g_ctx.ftVal,
           g_ctx.meoWaterPct, g_ctx.meoGasPct);
  f.print(buf);
  f.close();
}