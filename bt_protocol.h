#pragma once
#include <Arduino.h>
#include <SD.h>
#include "config.h"
#include "menu.h"
#include "state_machine.h"

static String btBuf;
static uint32_t btLastChar = 0;

inline void btSendStatus() {
  Serial1.print("MODE=");
  Serial1.print((int)g_ctx.state);
  Serial1.print(";GAS=");
  Serial1.print(g_ctx.gasVal, 3);
  Serial1.print(";AIR=");
  Serial1.print(g_ctx.airVal, 3);
  Serial1.print(";ADR=");
  Serial1.print(g_ctx.adrVal, 1);
  Serial1.print(";STM=");
  Serial1.print(g_ctx.steamVal, 3);
  Serial1.print(";WATER=");
  Serial1.print(g_ctx.waterPct, 0);
  Serial1.print(";WT=");
  Serial1.print(g_ctx.wtVal, 0);
  Serial1.print(";FT=");
  Serial1.print(g_ctx.ftVal, 0);
  Serial1.print("\n");
}

inline void btSendParam(uint8_t id) {
  if (id < 1 || id > 75) { Serial1.println("ERR"); return; }
  float* f = SET.getField(id);
  char buf[48];
  snprintf(buf, sizeof(buf), "OK;%d=%.3f\n", id, *f);
  Serial1.print(buf);
}

inline void btSetParam(uint8_t id, float v) {
  if (id < 1 || id > 75 || SET.isReadOnly(id)) { Serial1.println("ERR"); return; }
  if (v < SET.getMin(id) || v > SET.getMax(id)) { Serial1.println("ERR"); return; }
  *SET.getField(id) = v;
  saveSettings();
  Serial1.println("OK");
}

inline void btSendLog(const String& date) {
  char name[32];
  snprintf(name, sizeof(name), "LOG_%s.CSV", date.c_str());
  File f = SD.open(name, FILE_READ);
  if (!f) { Serial1.println("ERR"); return; }
  Serial1.println("LOG_START");
  while (f.available()) Serial1.write(f.read());
  Serial1.println("LOG_END");
  f.close();
}

inline void handleBtLine(const String& line) {
  if (line == "GET STATUS") { btSendStatus(); return; }
  if (line == "OPEN WATER") { relayWaterOpen(true); relayWaterClose(false); Serial1.println("OK"); return; }
  if (line == "CLOSE WATER") { relayWaterOpen(false); relayWaterClose(true); Serial1.println("OK"); return; }
  if (line == "STOP") {
    if (g_ctx.state == ST_RUN || g_ctx.state == ST_WARMUP) setState(ST_STOP_RAMP);
    Serial1.println("OK"); return;
  }
  if (line == "RESET") {
    if (g_ctx.state == ST_ALARM) { g_ctx.alarmCode = AL_NONE; setState(ST_IDLE); }
    Serial1.println("OK"); return;
  }
  if (line.startsWith("GET PARAM ")) { btSendParam(line.substring(10).toInt()); return; }
  if (line.startsWith("SET PARAM ")) {
    String rest = line.substring(10);
    int sp = rest.indexOf(' ');
    if (sp > 0) {
      int id = rest.substring(0, sp).toInt();
      float v = rest.substring(sp + 1).toFloat();
      btSetParam(id, v);
    } else Serial1.println("ERR");
    return;
  }
  if (line.startsWith("GET LOG ")) { btSendLog(line.substring(8)); return; }
  Serial1.println("ERR");
}

inline void handleBluetooth() {
  while (Serial1.available()) {
    char c = (char)Serial1.read();
    btLastChar = millis();
    if (c == '\n' || c == '\r') {
      if (btBuf.length() > 0) {
        btBuf.trim();
        if (btBuf.length() > 0) handleBtLine(btBuf);
        btBuf = "";
      }
    } else if (btBuf.length() < 200) btBuf += c;
  }
  if (btBuf.length() > 0 && millis() - btLastChar > 2000) btBuf = "";
}