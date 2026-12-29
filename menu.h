#pragma once
#include <Arduino.h>
#include <EEPROM.h>
#include "config.h"

struct Settings {
  float air_kp = 80.0f, air_ki = 2.0f, air_kd = 5.0f, air_ramp = 0.002f, air_max = 0.20f;
  float adr_kp = 2.0f, adr_ki = 0.1f, adr_kd = 0.0f, adr_target = -25.0f, adr_tol = 20.0f;
  float gas_max = 0.55f, gas_high_warn = 0.60f;
  float steam_target = 0.60f, steam_high_warn = 0.65f, steam_crit = 1.00f;
  float gas_kp = 5.0f, gas_ki = 0.1f, gas_min = 0.02f;
  float t_prep = 10.0f, t_pilot = 30.0f, t_spark_on = 10.0f, t_spark_off = 20.0f;
  float t_ign = 30.0f, t_mconf = 3.0f, t_retry = 60.0f, n_att = 3.0f;
  float t_after = 30.0f, t_pause_ign2 = 60.0f, gas_ign = 0.10f, air_ign = 0.05f;
  float t_warmup = 30.0f, gas_warmup = 0.20f, gas_warmup_fb = 0.45f;
  float w_vtgt = 50.0f, w_low = 30.0f, w_high = 70.0f;
  float v_step = 1500.0f, v_max = 5000.0f, v_pause_a = 3000.0f, v_pause_c = 15000.0f, w_corr_lo = 40.0f;
  float w_zero = 0.0f, w_open = 60.0f, g_zero = 0.0f, g_open = 60.0f;
  float g_ign_angle = 20.0f, meo_rev = 50.0f, meo_db = 2.0f;
  float g_off = 0.0f, a_off = 0.0f, adr_off = 0.0f, stm_off = 0.0f, wt_off = 0.0f, ft_off = 0.0f;
  float log_int = 60.0f, buz_en = 1.0f, reserve_57 = 0.0f, meo_max_move = 63.0f;
  float stop_th = 0.01f, stop_rt = 0.010f, t_sramp = 60.0f, t_spurg = 60.0f;
  float version_fw = 3.1f, version_app = 1.0f, serial_number = 0.0f;
  float run_time_h = 0.0f, run_time_d = 0.0f, start_count = 0.0f, alarm_count = 0.0f;
  float ign_fail_count = 0.0f, last_alarm_code = 0.0f, last_alarm_time = 0.0f;
  float calib_date = 0.0f, service_date = 0.0f, reserve_75 = 0.0f;

  float* getField(uint8_t id);
  bool   isReadOnly(uint8_t id);
  const char* getName(uint8_t id);
  const char* getUnit(uint8_t id);
  float  getMin(uint8_t id);
  float  getMax(uint8_t id);
  float  getStep(uint8_t id);
  uint8_t getGroup(uint8_t id);
  const char* getHint(uint8_t id);
};

extern Settings SET;

struct GroupDef { const char* title; uint8_t firstId; uint8_t count; };

static const GroupDef GROUPS[11] = {
  {"ПИД ВОЗДУХА",     1,  5},
  {"ПИД ДЫМОСОСА",    6,  5},
  {"ГАЗ, ПАР, ЛИМИТЫ",11, 8},
  {"РОЗЖИГ",          19, 12},
  {"ПРОГРЕВ",         31, 3},
  {"ВОДА",            34, 8},
  {"МЭО И AS5600",    42, 7},
  {"КАЛИБРОВКИ",      49, 6},
  {"СЕРВИС И ЛОГИ",   55, 4},
  {"ОСТАНОВКА",       59, 4},
  {"СЛУЖЕБНЫЕ",       63, 13}
};

enum MenuMode { MENU_CLOSED = 0, MENU_GROUP_LIST, MENU_PARAM_LIST, MENU_PARAM_EDIT };

struct MenuCtx {
  MenuMode mode = MENU_CLOSED;
  uint8_t groupIdx = 0, paramIdx = 0, editParamId = 0, editCursor = 0, blinkPhase = 0;
  float editValue = 0.0f;
  uint32_t blinkTimer = 0;
};

extern MenuCtx MENU;

inline void saveSettings() {
  uint16_t magic = EEPROM_MAGIC;
  EEPROM.put(EEPROM_ADDR, magic);
  EEPROM.put(EEPROM_ADDR + 2, SET);
}

inline void loadSettings() {
  uint16_t magic = 0;
  EEPROM.get(EEPROM_ADDR, magic);
  if (magic != EEPROM_MAGIC) {
    saveSettings();
    return;
  }
  EEPROM.get(EEPROM_ADDR + 2, SET);
}

inline float* Settings::getField(uint8_t id) {
  switch (id) {
    case 1: return &air_kp; case 2: return &air_ki; case 3: return &air_kd;
    case 4: return &air_ramp; case 5: return &air_max;
    case 6: return &adr_kp; case 7: return &adr_ki; case 8: return &adr_kd;
    case 9: return &adr_target; case 10: return &adr_tol;
    case 11: return &gas_max; case 12: return &gas_high_warn;
    case 13: return &steam_target; case 14: return &steam_high_warn;
    case 15: return &steam_crit; case 16: return &gas_kp;
    case 17: return &gas_ki; case 18: return &gas_min;
    case 19: return &t_prep; case 20: return &t_pilot;
    case 21: return &t_spark_on; case 22: return &t_spark_off;
    case 23: return &t_ign; case 24: return &t_mconf;
    case 25: return &t_retry; case 26: return &n_att;
    case 27: return &t_after; case 28: return &t_pause_ign2;
    case 29: return &gas_ign; case 30: return &air_ign;
    case 31: return &t_warmup; case 32: return &gas_warmup; case 33: return &gas_warmup_fb;
    case 34: return &w_vtgt; case 35: return &w_low; case 36: return &w_high;
    case 37: return &v_step; case 38: return &v_max;
    case 39: return &v_pause_a; case 40: return &v_pause_c;
    case 41: return &w_corr_lo;
    case 42: return &w_zero; case 43: return &w_open;
    case 44: return &g_zero; case 45: return &g_open;
    case 46: return &g_ign_angle; case 47: return &meo_rev; case 48: return &meo_db;
    case 49: return &g_off; case 50: return &a_off; case 51: return &adr_off;
    case 52: return &stm_off; case 53: return &wt_off; case 54: return &ft_off;
    case 55: return &log_int; case 56: return &buz_en;
    case 57: return &reserve_57; case 58: return &meo_max_move;
    case 59: return &stop_th; case 60: return &stop_rt;
    case 61: return &t_sramp; case 62: return &t_spurg;
    case 63: return &version_fw; case 64: return &version_app;
    case 65: return &serial_number; case 66: return &run_time_h;
    case 67: return &run_time_d; case 68: return &start_count;
    case 69: return &alarm_count; case 70: return &ign_fail_count;
    case 71: return &last_alarm_code; case 72: return &last_alarm_time;
    case 73: return &calib_date; case 74: return &service_date;
    case 75: return &reserve_75;
  }
  return &air_kp;
}

inline bool Settings::isReadOnly(uint8_t id) { return id >= 63; }

inline const char* Settings::getName(uint8_t id) {
  static const char* names[75] = {
    "Kp (Воздух)","Ki (Воздух)","Kd (Воздух)","AIR_RAMP","AIR_MAX",
    "Kp (Дым)","Ki (Дым)","Kd (Дым)","Уст. разр.","Допуск разр.",
    "Лимит газа","Порог газа","Уставка пара","Порог пара","Крит. пар",
    "Kp газа","Ki газа","Газ мин.",
    "T_PREP_IGN","T_PILOT_OPEN","T_SPARK_ON","T_SPARK_OFF","T_IGN_ATTEMPT",
    "T_MCONF","T_RETRY_DELAY","N_IGN_ATTEMPTS","T_AFTER_SUCCESS","T_PAUSE_IGN_2",
    "GAS_IGN_PRESSURE","AIR_IGN_BASE",
    "T_WARMUP","GAS_WARMUP","GAS_WARMUP_FB",
    "Цель воды","Нижн. порог","Верхн. порог","Время шага","Защита мотора",
    "Пауза активная","Пауза коррекции","W_CORR_LO",
    "Кран вода 0","Кран вода 100","Кран газ 0","Кран газ 100",
    "Угол розжига газа","Пауза реверса","Допуск положения",
    "Калибровка газа","Калибровка воздуха","Калибровка разр.",
    "Калибровка пара","Калибровка T воды","Калибровка T дыма",
    "Интервал логов","Звук","Резерв 57","Макс. ход МЭО",
    "Порог STOP","Скорость снижения","Время снижения","Длит. продувки",
    "Версия ПО","Версия прил.","Серийный №","Наработка ч","Наработка д",
    "Запусков","Аварий","Неудач розжига","Код посл. аварии",
    "Время посл. аварии","Дата калибровки","Дата ТО","Резерв"
  };
  return names[id - 1];
}

inline const char* Settings::getUnit(uint8_t id) {
  static const char* units[75] = {
    "","","","","кПа",
    "","","","Па","Па",
    "кПа","кПа","МПа","МПа","МПа",
    "","","кПа",
    "с","с","с","с","с","с","с","","с","с","кПа","кПа",
    "мин","кПа","кПа",
    "%","%","%","мс","мс","мс","мс","%",
    "°","°","°","°","°","мс","°",
    "кПа","кПа","Па","МПа","°C","°C",
    "мин","","","с",
    "кПа","кПа/с","с","с",
    "","","","ч","д","","","","","","","",""
  };
  return units[id - 1];
}

inline float Settings::getMin(uint8_t id) {
  static const float mins[75] = {
    0,0,0,0.0005f,0.10f,
    0,0,0,-250,5,
    0.20f,0.30f,0.20f,0.40f,0.60f,0,0,0,
    3,10,2,5,10,1,10,1,5,10,0.05f,0.02f,
    5,0.10f,0.20f,
    20,10,50,500,1000,1000,5000,20,
    0,0,0,0,0,50,0.5f,
    -0.05f,-0.05f,-50,-0.05f,-20,-20,
    1,0,0,10,
    0.005f,0.002f,10,10,
    0,0,0,0,0,0,0,0,0,0,0,0,0
  };
  return mins[id - 1];
}

inline float Settings::getMax(uint8_t id) {
  static const float maxs[75] = {
    200,10,20,0.01f,0.35f,
    20,5,5,250,100,
    0.80f,1.00f,1.50f,1.50f,2.50f,100,10,0.10f,
    30,60,20,40,60,10,300,5,120,300,0.30f,0.10f,
    120,0.40f,0.55f,
    90,50,90,5000,10000,10000,60000,50,
    360,360,360,360,100,500,10,
    0.05f,0.05f,50,0.05f,20,20,
    1440,1,1,120,
    0.05f,0.05f,300,300,
    100,100,999999,999999,99999,999999,999999,999999,999,2e9f,2e9f,2e9f,100
  };
  return maxs[id - 1];
}

inline float Settings::getStep(uint8_t id) {
  static const float steps[75] = {
    1,0.1f,0.5f,0.0005f,0.01f,
    0.1f,0.05f,0.05f,1,1,
    0.01f,0.01f,0.01f,0.01f,0.01f,0.1f,0.05f,0.005f,
    1,1,1,1,1,1,1,1,1,1,0.01f,0.005f,
    1,0.01f,0.01f,
    1,1,1,100,100,100,500,1,
    0.1f,0.1f,0.1f,0.1f,1,10,0.5f,
    0.001f,0.001f,1,0.001f,0.5f,0.5f,
    1,1,1,1,
    0.005f,0.002f,1,1,
    0.1f,0.1f,1,1,1,1,1,1,1,1,1,1,1
  };
  return steps[id - 1];
}

inline uint8_t Settings::getGroup(uint8_t id) {
  for (uint8_t g = 0; g < 11; g++) {
    if (id >= GROUPS[g].firstId && id < GROUPS[g].firstId + GROUPS[g].count) return g;
  }
  return 0;
}

inline const char* Settings::getHint(uint8_t id) {
  switch (id) {
    case 11: return "Жёсткий максимум газа";
    case 15: return ">=1.0 снижение, >=2.0 закрыть";
    case 31: return "Длительность прогрева";
    case 42: return "Угол AS5600 (закрыт)";
    case 46: return "Угол МЭО на розжиге";
    case 58: return "Таймаут полного хода МЭО";
    default: return "";
  }
}

inline void menuOpen() {
  MENU.mode = MENU_GROUP_LIST;
  MENU.groupIdx = 0;
  MENU.paramIdx = 0;
}

inline void menuNext() {
  if (MENU.mode == MENU_GROUP_LIST) {
    MENU.groupIdx = (MENU.groupIdx + 1) % 11;
  } else if (MENU.mode == MENU_PARAM_LIST) {
    MENU.paramIdx = (MENU.paramIdx + 1) % GROUPS[MENU.groupIdx].count;
  } else if (MENU.mode == MENU_PARAM_EDIT) {
    MENU.paramIdx = (MENU.paramIdx + 1) % GROUPS[MENU.groupIdx].count;
    uint8_t id = GROUPS[MENU.groupIdx].firstId + MENU.paramIdx;
    MENU.editParamId = id;
    MENU.editValue = *SET.getField(id);
  }
}

inline void menuPrev() {
  if (MENU.mode == MENU_GROUP_LIST) {
    MENU.groupIdx = (MENU.groupIdx + 10) % 11;
  } else if (MENU.mode == MENU_PARAM_LIST) {
    MENU.paramIdx = (MENU.paramIdx + GROUPS[MENU.groupIdx].count - 1) % GROUPS[MENU.groupIdx].count;
  } else if (MENU.mode == MENU_PARAM_EDIT) {
    MENU.paramIdx = (MENU.paramIdx + GROUPS[MENU.groupIdx].count - 1) % GROUPS[MENU.groupIdx].count;
    uint8_t id = GROUPS[MENU.groupIdx].firstId + MENU.paramIdx;
    MENU.editParamId = id;
    MENU.editValue = *SET.getField(id);
  }
}

inline void menuPlus() {
  if (MENU.mode == MENU_PARAM_EDIT) {
    uint8_t id = MENU.editParamId;
    if (SET.isReadOnly(id)) return;
    float step = SET.getStep(id);
    float maxV = SET.getMax(id);
    MENU.editValue += step;
    if (MENU.editValue > maxV) MENU.editValue = maxV;
  }
}

inline void menuMinus() {
  if (MENU.mode == MENU_PARAM_EDIT) {
    uint8_t id = MENU.editParamId;
    if (SET.isReadOnly(id)) return;
    float step = SET.getStep(id);
    float minV = SET.getMin(id);
    MENU.editValue -= step;
    if (MENU.editValue < minV) MENU.editValue = minV;
  }
}

inline void menuSelect() {
  if (MENU.mode == MENU_GROUP_LIST) {
    MENU.mode = MENU_PARAM_LIST;
    MENU.paramIdx = 0;
  } else if (MENU.mode == MENU_PARAM_LIST) {
    uint8_t id = GROUPS[MENU.groupIdx].firstId + MENU.paramIdx;
    if (!SET.isReadOnly(id)) {
      MENU.mode = MENU_PARAM_EDIT;
      MENU.editParamId = id;
      MENU.editValue = *SET.getField(id);
    }
  } else if (MENU.mode == MENU_PARAM_EDIT) {
    uint8_t id = MENU.editParamId;
    *SET.getField(id) = MENU.editValue;
    saveSettings();
    MENU.mode = MENU_PARAM_LIST;
  }
}

inline void menuBack() {
  if (MENU.mode == MENU_PARAM_EDIT) {
    MENU.mode = MENU_PARAM_LIST;
  } else if (MENU.mode == MENU_PARAM_LIST) {
    MENU.mode = MENU_GROUP_LIST;
  } else if (MENU.mode == MENU_GROUP_LIST) {
    MENU.mode = MENU_CLOSED;
  }
}

inline void menuTick() {
  if (MENU.mode == MENU_PARAM_EDIT) {
    if (millis() - MENU.blinkTimer >= 1000) {
      MENU.blinkTimer = millis();
      MENU.blinkPhase ^= 1;
    }
  }
}