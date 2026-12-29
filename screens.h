#pragma once
#include <Arduino.h>
#include <TFT_eSPI.h>
#include "config.h"
#include "menu.h"
#include "state_machine.h"

extern TFT_eSPI tft;

#define CL_BG     0x0861
#define CL_PANEL  0x10E3
#define CL_BORDER 0x1926
#define CL_TEXT   0xEF7B
#define CL_MUTED  0x8CB3
#define CL_DIM    0x5B0C
#define CL_CYAN   0x07FF
#define CL_GREEN  0x2D4C
#define CL_YELLOW 0xFDC0
#define CL_RED    0xF1C5
#define CL_BLUE   0x0DFF

void drawMenuScreen();
void drawAlarmScreen();

inline void tftClear() { tft.fillScreen(CL_BG); }

inline void tftHeader(const char* title, const char* status, uint16_t titleColor = CL_CYAN) {
  tft.fillRect(0, 0, 320, 32, CL_PANEL);
  tft.setTextColor(titleColor);
  tft.setTextSize(2);
  tft.setCursor(8, 8);
  tft.print(title);
  if (status != nullptr) {
    tft.setTextColor(CL_MUTED);
    tft.setTextSize(1);
    tft.setCursor(230, 12);
    tft.print(status);
  }
}

inline void tftRow(int y, const char* k, const char* v, uint16_t valColor = CL_TEXT) {
  tft.setTextColor(CL_MUTED);
  tft.setTextSize(1);
  tft.setCursor(8, y);
  tft.print(k);
  tft.setTextColor(valColor);
  int w = strlen(v);
  tft.setCursor(312 - w * 6, y);
  tft.print(v);
}

inline void tftSeparator(int y) {
  tft.drawFastHLine(8, y, 304, CL_BORDER);
}

inline void tftCenteredBox(int y, int h, const char* line1, const char* line2, uint16_t color) {
  tft.drawRoundRect(8, y, 304, h, 8, color);
  tft.setTextColor(color);
  tft.setTextSize(2);
  int l1 = strlen(line1);
  tft.setCursor(160 - l1 * 6, y + h/2 - 14);
  tft.print(line1);
  if (line2 != nullptr && strlen(line2) > 0) {
    tft.setTextSize(1);
    int l2 = strlen(line2);
    tft.setCursor(160 - l2 * 3, y + h/2 + 6);
    tft.print(line2);
  }
}

inline void fmt3(float v, char* out) { snprintf(out, 16, "%.3f", v); }
inline void fmt2(float v, char* out) { snprintf(out, 16, "%.2f", v); }
inline void fmt1(float v, char* out) { snprintf(out, 16, "%.1f", v); }
inline void fmt0(float v, char* out) { snprintf(out, 16, "%.0f", v); }

inline void fmtTime(uint32_t sec, char* out) {
  uint32_t m = sec / 60;
  uint32_t s = sec % 60;
  snprintf(out, 16, "%02lu:%02lu", (unsigned long)m, (unsigned long)s);
}

inline void drawScreen() {
  if (MENU.mode != MENU_CLOSED) {
    drawMenuScreen();
    return;
  }
  if (g_ctx.state == ST_ALARM) {
    drawAlarmScreen();
    return;
  }
  tftClear();
  char buf[24];

  switch (g_ctx.state) {
    case ST_IDLE: {
      tftHeader("ОЖИДАНИЕ ПУСКА", "SD* BT* RTC*", CL_CYAN);
      tftRow(44, "СИСТЕМА", "ГОТОВА", CL_GREEN);
      tftRow(64, "КРАН ГАЗА", "ЗАКРЫТ", CL_GREEN);
      tftRow(84, "КРАН ВОДЫ", "50%", CL_CYAN);
      tftRow(104, "ВОДА", "50%", CL_GREEN);
      tftSeparator(130);
      tftCenteredBox(180, 70, "КОТЁЛ ГОТОВ", "К ЗАПУСКУ", CL_GREEN);
      tft.setTextColor(CL_MUTED);
      tft.setTextSize(1);
      tft.setCursor(8, 300);
      tft.print("ПУСК -> запуск");
      break;
    }
    case ST_VENTILATION: {
      tftHeader("ВЕНТИЛЯЦИЯ ТОПКИ", "SD* BT* RTC*", CL_YELLOW);
      uint32_t rem = 480 - (elapsed() / 1000);
      char tbuf[16];
      fmtTime(rem, tbuf);
      tftRow(64, "ОСТАЛОСЬ", tbuf, CL_GREEN);
      fmt3(g_ctx.airVal, buf);
      tftRow(96, "ВОЗДУХ", buf, CL_TEXT);
      fmt0(g_ctx.waterPct, buf);
      tftRow(128, "ВОДА", buf, CL_GREEN);
      tftRow(160, "ГАЗ", "ЗАКРЫТ", CL_DIM);
      fmt0(g_ctx.adrVal, buf);
      tftRow(192, "РАЗР-Е", buf, CL_TEXT);
      break;
    }
    case ST_IGN_1:
    case ST_IGN_2: {
      char header[24];
      snprintf(header, sizeof(header), "РОЗЖИГ %d ГОРЕЛКИ", (g_ctx.state == ST_IGN_1 ? 1 : 2));
      tftHeader(header, "SD* BT* RTC*", CL_YELLOW);
      tft.setTextColor(CL_TEXT);
      tft.setTextSize(1);
      tft.setCursor(8, 44);
      tft.print("ОЖИДАНИЕ ПЛАМЕНИ");
      tftRow(68, "ИСКРА", g_ctx.ignSparkPhase == 0 ? "ВКЛ" : "ВЫКЛ", CL_YELLOW);
      tftRow(88, "ЗАПАЛЬНЫЙ", g_ctx.pilotClosed ? "ЗАКРЫТ" : "ОТКРЫТ", CL_YELLOW);
      uint32_t rem = SET.t_pilot - elapsed() / 1000;
      if (rem > 999999) rem = 0;
      snprintf(buf, sizeof(buf), "%lu с", (unsigned long)rem);
      tftRow(108, "ОСТАЛОСЬ", buf, CL_TEXT);
      tftSeparator(130);
      fmt3(g_ctx.gasVal, buf);
      tftRow(144, "ГАЗ", buf, CL_TEXT);
      fmt3(g_ctx.airVal, buf);
      tftRow(164, "ВОЗДУХ", buf, CL_TEXT);
      fmt0(g_ctx.adrVal, buf);
      tftRow(184, "РАЗР-Е", buf, CL_TEXT);
      snprintf(buf, sizeof(buf), "%d/%d", g_ctx.ignAttempt, (int)SET.n_att);
      tftRow(300, "ПОПЫТКА", buf, CL_MUTED);
      break;
    }
    case ST_WARMUP: {
      tftHeader("ПРОГРЕВ КОТЛА", "SD* BT* RTC*", CL_CYAN);
      uint32_t rem = (uint32_t)(SET.t_warmup * 60.0f) - elapsed() / 1000;
      if (rem > 999999) rem = 0;
      fmtTime(rem, buf);
      tftRow(64, "ОСТАЛОСЬ", buf, CL_GREEN);
      fmt3(g_ctx.gasVal, buf);
      tftRow(96, "ГАЗ", buf, CL_TEXT);
      fmt3(g_ctx.airVal, buf);
      tftRow(128, "ВОЗДУХ", buf, CL_CYAN);
      fmt2(g_ctx.steamVal, buf);
      tftRow(160, "ПАР", buf, CL_YELLOW);
      fmt0(g_ctx.waterPct, buf);
      tftRow(192, "ВОДА", buf, CL_GREEN);
      fmt0(g_ctx.wtVal, buf);
      tftRow(224, "Т.ВОДЫ", buf, CL_TEXT);
      fmt0(g_ctx.ftVal, buf);
      tftRow(256, "Т.ДЫМА", buf, CL_TEXT);
      break;
    }
    case ST_RUN: {
      tftHeader("РЕЖИМ: РАБОТА", "SD* BT* RTC*", CL_GREEN);
      fmt3(g_ctx.gasVal, buf);
      tftRow(64, "ГАЗ", buf, CL_TEXT);
      fmt3(g_ctx.airVal, buf);
      tftRow(96, "ВОЗДУХ", buf, CL_CYAN);
      fmt0(g_ctx.adrVal, buf);
      tftRow(128, "РАЗР-Е", buf, CL_TEXT);
      fmt2(g_ctx.steamVal, buf);
      tftRow(160, "ПАР", buf, CL_YELLOW);
      tftSeparator(184);
      fmt0(g_ctx.waterPct, buf);
      tftRow(200, "ВОДА", buf, CL_GREEN);
      uint16_t w = (uint16_t)(g_ctx.waterPct * 3.04f);
      tft.drawRoundRect(8, 224, 304, 16, 4, CL_BORDER);
      tft.fillRect(10, 226, w, 12, CL_GREEN);
      fmt0(g_ctx.wtVal, buf);
      tftRow(260, "Т.ВОДЫ", buf, CL_TEXT);
      fmt0(g_ctx.ftVal, buf);
      tftRow(290, "Т.ДЫМА", buf, CL_TEXT);
      fmt0(g_ctx.meoWaterPct, buf);
      tftRow(320, "КРАН ВОДЫ", buf, CL_CYAN);
      fmt0(g_ctx.meoGasPct, buf);
      tftRow(350, "КРАН ГАЗА", buf, CL_GREEN);
      break;
    }
    case ST_STOP_RAMP:
    case ST_STOP_PURGE:
    case ST_STOP_FIN: {
      const char* t = "ОСТАНОВКА";
      if (g_ctx.state == ST_STOP_PURGE) t = "ПРОДУВКА";
      else if (g_ctx.state == ST_STOP_FIN) t = "ОСТАНОВЛЕН";
      tftHeader(t, "SD* BT* RTC*", CL_YELLOW);
      fmt3(g_ctx.gasVal, buf);
      tftRow(64, "ГАЗ", buf, CL_TEXT);
      fmt3(g_ctx.airVal, buf);
      tftRow(96, "ВОЗДУХ", buf, CL_CYAN);
      tftRow(128, "КРАН ГАЗА", "ЗАКРЫТ", CL_GREEN);
      break;
    }
    default:
      tftHeader("СОСТОЯНИЕ ?", nullptr, CL_MUTED);
      break;
  }
}

inline void drawAlarmScreen() {
  tftClear();
  tft.fillRect(0, 0, 320, 480, 0x1001);
  tft.setTextColor(CL_RED);
  tft.setTextSize(2);
  tft.setCursor(8, 16);
  tft.print("АВАРИЯ");

  const char* title = "АВАРИЯ";
  const char* detail = "";
  switch (g_ctx.alarmCode) {
    case AL_SENSOR_GAS:   title = "ОБРЫВ ГАЗА"; detail = "Проверьте провод"; break;
    case AL_SENSOR_AIR:   title = "ОБРЫВ ВОЗДУХА"; detail = "Проверьте провод"; break;
    case AL_SENSOR_ADR:   title = "ОБРЫВ РАЗРЯЖЕНИЯ"; detail = "Проверьте провод"; break;
    case AL_SENSOR_STEAM: title = "ОБРЫВ ПАРА"; detail = "Проверьте провод"; break;
    case AL_SENSOR_WT:    title = "ОБРЫВ T.ВОДЫ"; detail = "Проверьте провод"; break;
    case AL_SENSOR_FT:    title = "ОБРЫВ T.ДЫМА"; detail = "Проверьте провод"; break;
    case AL_GAS_LOST:     title = "ГАЗ ПРОПАЛ"; detail = "Давление < 0.02 кПа"; break;
    case AL_IGN_FAIL:     title = "АВАРИЯ КОТЛА"; detail = "3 попытки розжига"; break;
    case AL_STEAM_CRIT_2: title = "ПАР >= 2.00 МПа"; detail = "Газ закрыт"; break;
    case AL_WATER_VALVE:  title = "КЛАПАН ВОДЫ"; detail = "Заклинило (5с)"; break;
    case AL_AS5600_GAS:   title = "НЕТ СВЯЗИ AS5600"; detail = "Кран газа"; break;
    case AL_AS5600_WATER: title = "НЕТ СВЯЗИ AS5600"; detail = "Кран воды"; break;
    case AL_MEO_STUCK:    title = "МЭО ЗАКЛИНИЛО"; detail = "Ход не меняется"; break;
  }
  tft.setTextColor(CL_RED);
  tft.setTextSize(3);
  tft.setCursor(8, 60);
  tft.print(title);
  tft.setTextColor(CL_TEXT);
  tft.setTextSize(2);
  tft.setCursor(8, 130);
  tft.print(detail);
  tft.setTextColor(CL_MUTED);
  tft.setTextSize(1);
  tft.setCursor(8, 180);
  tft.print("1-е СБРОС - звук off");
  tft.setCursor(8, 196);
  tft.print("2-е СБРОС - в ОЖИДАНИЕ");
  tft.drawRoundRect(8, 380, 304, 60, 12, CL_RED);
  tft.fillRect(10, 382, 300, 56, 0x4121);
  tft.setTextColor(CL_TEXT);
  tft.setTextSize(3);
  int l = strlen("СБРОС");
  tft.setCursor(160 - l * 9, 398);
  tft.print("СБРОС");
}

inline void drawMenuScreen() {
  tftClear();
  if (MENU.mode == MENU_GROUP_LIST) {
    tftHeader("ИНЖЕНЕРНОЕ МЕНЮ", "1 / 11", CL_CYAN);
    tft.setTextSize(1);
    for (int i = 0; i < 11; i++) {
      int y = 44 + i * 32;
      if (i == MENU.groupIdx) {
        tft.fillRect(8, y, 304, 28, 0x0E1A24);
        tft.setTextColor(CL_CYAN);
      } else {
        tft.setTextColor(CL_TEXT);
      }
      tft.setCursor(16, y + 8);
      tft.print(i + 1);
      tft.setCursor(40, y + 8);
      tft.print(GROUPS[i].title);
    }
    return;
  }

  if (MENU.mode == MENU_PARAM_LIST) {
    const GroupDef& g = GROUPS[MENU.groupIdx];
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "ГРУППА %d", MENU.groupIdx + 1);
    tftHeader(hdr, "ЭКРАН -> далее", CL_CYAN);
    tft.setTextSize(1);
    uint8_t cnt = g.count;
    uint8_t start = 0;
    if (MENU.paramIdx >= 8) start = MENU.paramIdx - 7;
    for (uint8_t i = 0; i < 8 && (start + i) < cnt; i++) {
      uint8_t pi = start + i;
      uint8_t id = g.firstId + pi;
      int y = 44 + i * 32;
      if (pi == MENU.paramIdx) {
        tft.fillRect(8, y, 304, 28, 0x0E1A24);
        tft.setTextColor(CL_CYAN);
      } else {
        tft.setTextColor(CL_TEXT);
      }
      tft.setCursor(16, y + 8);
      tft.print(SET.getName(id));
      if (SET.isReadOnly(id)) {
        tft.setTextColor(CL_DIM);
        tft.setCursor(270, y + 8);
        tft.print("(RO)");
      } else {
        float* f = SET.getField(id);
        char v[16];
        snprintf(v, sizeof(v), "%.2f", *f);
        tft.setTextColor(CL_MUTED);
        tft.setCursor(260, y + 8);
        tft.print(v);
      }
    }
    return;
  }

  if (MENU.mode == MENU_PARAM_EDIT) {
    uint8_t id = MENU.editParamId;
    tftHeader("ПАРАМЕТР", " ", CL_CYAN);
    tft.setTextSize(1);
    tft.setTextColor(CL_MUTED);
    tft.setCursor(8, 44);
    char num[24];
    snprintf(num, sizeof(num), "ПАРАМЕТР [%d/75]", id);
    tft.print(num);
    tft.setTextColor(CL_CYAN);
    tft.setTextSize(2);
    tft.setCursor(8, 62);
    tft.print(SET.getName(id));
    if (MENU.blinkPhase == 0) {
      tft.setTextColor(CL_GREEN);
      tft.setTextSize(5);
      tft.setCursor(8, 96);
      char val[16];
      snprintf(val, sizeof(val), "%.2f", MENU.editValue);
      tft.print(val);
    }
    tft.setTextColor(CL_MUTED);
    tft.setTextSize(2);
    tft.setCursor(210, 132);
    tft.print(SET.getUnit(id));
    tft.setTextSize(1);
    tft.setCursor(8, 180);
    snprintf(num, sizeof(num), "(мин %.2f | макс %.2f)", SET.getMin(id), SET.getMax(id));
    tft.print(num);
    tft.drawFastHLine(8, 200, 304, CL_BORDER);
    tft.setCursor(8, 208);
    tft.print(SET.getHint(id));
    tft.setTextColor(CL_MUTED);
    tft.setCursor(8, 448);
    tft.print("+/- изменить");
    tft.setCursor(160, 448);
    tft.print("СБРОС сохранить");
    tft.setCursor(8, 464);
    tft.print("ЭКРАН далее");
  }
}