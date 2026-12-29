#pragma once
#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "pid.h"
#include "menu.h"

enum State {
  ST_IDLE=0, ST_VENTILATION, ST_VENT_FINISH, ST_PREP_IGN_1, ST_IGN_1,
  ST_IGN_1_OK, ST_PREP_IGN_2, ST_IGN_2, ST_IGN_2_OK, ST_WARMUP, ST_RUN,
  ST_STOP_RAMP, ST_STOP_PURGE, ST_STOP_FIN, ST_SVC_PURGE, ST_SVC_AIR, ST_ALARM
};

enum AlarmCode {
  AL_NONE=0, AL_SENSOR_GAS, AL_SENSOR_AIR, AL_SENSOR_ADR, AL_SENSOR_STEAM,
  AL_SENSOR_WT, AL_SENSOR_FT, AL_GAS_LOST, AL_IGN_FAIL, AL_STEAM_CRIT_2,
  AL_WATER_VALVE, AL_AS5600_GAS, AL_AS5600_WATER, AL_MEO_STUCK
};

struct SystemCtx {
  State state = ST_IDLE;
  uint32_t stateStart = 0, stateTimer = 0;
  uint8_t  stateSub = 0;
  uint32_t lastFastTick=0, lastScreenTick=0, lastLogTick=0;
  float gasVal=0, airVal=0, adrVal=0, steamVal=0, wtVal=0, ftVal=0, waterPct=50;
  bool flame1=false, flame2=false;
  bool sensorGasOk=true, sensorAirOk=true, sensorAdrOk=true, sensorSteamOk=true, sensorWtOk=true, sensorFtOk=true;
  float gasSp=0, airSp=0, adrSp=-25, airFanHz=0, adrFanHz=0;
  float meoWaterAngle=0, meoGasAngle=0, meoWaterPct=0, meoGasPct=0;
  uint8_t as5600ErrWater=0, as5600ErrGas=0;
  bool meoWaterOnline=true, meoGasOnline=true, meoGasMoving=false;
  uint32_t meoGasMoveStart=0;
  float meoGasStartAngle=0;
  uint8_t waterValveState=0;
  uint32_t waterValveStart=0;
  uint8_t ignAttempt=0, ignSparkPhase=0, flameConfirmCount=0;
  uint32_t ignSparkTimer=0, pilotCloseAt=0;
  bool flame1Prev=false, flame2Prev=false, pilotClosed=false;
  uint8_t buzzerPattern=0;
  AlarmCode alarmCode=AL_NONE;
  bool alarmMuted=false;
  uint32_t runTimeSec=0, startCount=0, logCountdown=0;
  bool warnGasLost=false, warnGasHigh=false, warnSteamHigh=false, warnWaterCrit=false, warnFlueHigh=false;
};

extern SystemCtx g_ctx;
extern PID pidAir, pidAdr, pidGas;

// Прототипы
void setState(State s);
void emergencyStop();
void alarmTrigger(AlarmCode code);
void startIgnition(uint8_t attempt);
void controlSpark();
void controlWater();
void checkAs5600();
void checkSensors();
void tickStateMachine();
void relayWaterOpen(bool on);
void relayWaterClose(bool on);
void relayKeg1(bool on);
void relayKeg2(bool on);
void relayIvn1(bool on);
void relayIvn2(bool on);
void relayMeoWaterOpen(bool on);
void relayMeoWaterClose(bool on);
void relayMeoGasOpen(bool on);
void relayMeoGasClose(bool on);
void buzzer(bool on);
float readAs5600(uint8_t tcaCh);
void tcaSelect(uint8_t ch);
void setAirDac(float hz);
void setAdrDac(float hz);
void setMeoGasPosition(float pct);
void setMeoWaterPosition(float pct);
void logEvent(const char* type, const char* detail);
bool digitalReadSafe(uint8_t id);

inline uint32_t elapsed() { return millis() - g_ctx.stateStart; }

void setState(State s) {
  g_ctx.state = s;
  g_ctx.stateStart = millis();
  g_ctx.stateSub = 0;
  g_ctx.stateTimer = 0;
  g_ctx.ignSparkPhase = 0;
  g_ctx.ignSparkTimer = 0;
  g_ctx.pilotClosed = false;
}

void emergencyStop() {
  relayKeg1(false); relayKeg2(false);
  relayIvn1(false); relayIvn2(false);
  relayMeoGasOpen(false); relayMeoGasClose(true);
  relayWaterOpen(false); relayWaterClose(true);
  relayMeoWaterOpen(false); relayMeoWaterClose(false);
}

void alarmTrigger(AlarmCode code) {
  g_ctx.alarmCode = code;
  g_ctx.alarmMuted = false;
  emergencyStop();
  g_ctx.buzzerPattern = 3;
  SET.alarm_count += 1.0f;
  SET.last_alarm_code = (float)code;
  saveSettings();
  setState(ST_ALARM);
  logEvent("ALARM", "TRIGGER");
}

void startIgnition(uint8_t attempt) {
  g_ctx.ignAttempt = attempt;
  g_ctx.ignSparkPhase = 0;
  g_ctx.ignSparkTimer = millis();
  g_ctx.flameConfirmCount = 0;
  g_ctx.flame1Prev = false;
  g_ctx.flame2Prev = false;
  g_ctx.pilotClosed = false;
  g_ctx.pilotCloseAt = 0;
}

void controlSpark() {
  uint32_t now = millis();
  uint32_t onMs = (uint32_t)(SET.t_spark_on * 1000.0f);
  uint32_t offMs = (uint32_t)(SET.t_spark_off * 1000.0f);
  if (g_ctx.ignSparkPhase == 0) {
    relayIvn1(true); relayIvn2(true);
    if (now - g_ctx.ignSparkTimer >= onMs) {
      relayIvn1(false); relayIvn2(false);
      g_ctx.ignSparkPhase = 1;
      g_ctx.ignSparkTimer = now;
    }
  } else {
    if (now - g_ctx.ignSparkTimer >= offMs) {
      g_ctx.ignSparkPhase = 0;
      g_ctx.ignSparkTimer = now;
    }
  }
}

void controlWater() {
  uint32_t now = millis();
  if (g_ctx.waterValveState != 0 && (now - g_ctx.waterValveStart >= WATER_VALVE_TIMEOUT_MS)) {
    relayWaterOpen(false);
    relayWaterClose(false);
    g_ctx.waterValveState = 0;
    g_ctx.buzzerPattern = 2;
    logEvent("WARN", "WATER_VALVE_STUCK");
    return;
  }
  if (g_ctx.waterPct < SET.w_low) {
    if (g_ctx.waterValveState != 1) {
      relayWaterOpen(true); relayWaterClose(false);
      g_ctx.waterValveState = 1;
      g_ctx.waterValveStart = now;
    }
  } else if (g_ctx.waterPct > SET.w_high) {
    if (g_ctx.waterValveState != 2) {
      relayWaterOpen(false); relayWaterClose(true);
      g_ctx.waterValveState = 2;
      g_ctx.waterValveStart = now;
    }
  } else {
    if (g_ctx.waterValveState != 0) {
      relayWaterOpen(false); relayWaterClose(false);
      g_ctx.waterValveState = 0;
    }
  }
}

void checkAs5600() {
  float w = readAs5600(TCA_CH_WATER);
  if (isnan(w)) {
    if (++g_ctx.as5600ErrWater >= AS5600_ERR_LIMIT) {
      g_ctx.meoWaterOnline = false;
      g_ctx.buzzerPattern = 2;
      logEvent("WARN", "AS5600_WATER_LOST");
    }
  } else {
    g_ctx.as5600ErrWater = 0;
    g_ctx.meoWaterOnline = true;
    g_ctx.meoWaterAngle = w;
    float rng = SET.w_open - SET.w_zero;
    if (rng < 1.0f) rng = 60.0f;
    g_ctx.meoWaterPct = (w - SET.w_zero) / rng * 100.0f;
    if (g_ctx.meoWaterPct < 0.0f) g_ctx.meoWaterPct = 0.0f;
    if (g_ctx.meoWaterPct > 100.0f) g_ctx.meoWaterPct = 100.0f;
  }

  float g = readAs5600(TCA_CH_GAS);
  if (isnan(g)) {
    if (++g_ctx.as5600ErrGas >= AS5600_ERR_LIMIT) {
      g_ctx.meoGasOnline = false;
      g_ctx.buzzerPattern = 2;
      logEvent("WARN", "AS5600_GAS_LOST");
    }
  } else {
    g_ctx.as5600ErrGas = 0;
    g_ctx.meoGasOnline = true;
    g_ctx.meoGasAngle = g;
    float rng = SET.g_open - SET.g_zero;
    if (rng < 1.0f) rng = 60.0f;
    g_ctx.meoGasPct = (g - SET.g_zero) / rng * 100.0f;
    if (g_ctx.meoGasPct < 0.0f) g_ctx.meoGasPct = 0.0f;
    if (g_ctx.meoGasPct > 100.0f) g_ctx.meoGasPct = 100.0f;
  }
}

void checkSensors() {
  g_ctx.sensorGasOk = sensorConnected(AIN_GAS);
  g_ctx.sensorAirOk = sensorConnected(AIN_AIR);
  g_ctx.sensorAdrOk = sensorConnected(AIN_ADR);
  g_ctx.sensorSteamOk = sensorConnected(AIN_STEAM);
  g_ctx.sensorWtOk = sensorConnected(AIN_WT);
  g_ctx.sensorFtOk = sensorConnected(AIN_FT);
}

void tickStateMachine() {
  uint32_t now = millis();
  uint32_t el = elapsed();

  switch (g_ctx.state) {
    case ST_IDLE: {
      relayKeg1(false); relayKeg2(false);
      relayIvn1(false); relayIvn2(false);
      relayMeoGasOpen(false); relayMeoGasClose(true);
      relayMeoWaterOpen(false); relayMeoWaterClose(false);
      relayWaterOpen(false); relayWaterClose(false);
      g_ctx.gasSp = 0.0f;
      g_ctx.airSp = 0.0f;
      g_ctx.airFanHz = 0.0f;
      g_ctx.adrFanHz = 0.0f;
      g_ctx.buzzerPattern = 0;
      if (digitalReadSafe(IN_START) == LOW) {
        SET.start_count += 1.0f;
        saveSettings();
        setState(ST_VENTILATION);
      }
      break;
    }

    case ST_VENTILATION: {
      g_ctx.airFanHz = 50.0f;
      g_ctx.adrFanHz = 25.0f;
      g_ctx.adrSp = SET.adr_target;
      relayMeoGasClose(true); relayMeoGasOpen(false);
      if (g_ctx.waterPct < SET.w_vtgt) {
        relayWaterOpen(true); relayWaterClose(false);
      } else {
        relayWaterOpen(false); relayWaterClose(false);
      }
      if (el >= 480000UL) setState(ST_VENT_FINISH);
      break;
    }

    case ST_VENT_FINISH: {
      g_ctx.airFanHz = 10.0f;
      g_ctx.adrFanHz = 25.0f;
      if (el >= 5000) setState(ST_PREP_IGN_1);
      break;
    }

    case ST_PREP_IGN_1: {
      g_ctx.airFanHz = 10.0f;
      g_ctx.adrFanHz = 25.0f;
      if (el >= (uint32_t)(SET.t_prep * 1000.0f)) {
        startIgnition(1);
        setState(ST_IGN_1);
      }
      break;
    }

    case ST_IGN_1: {
      relayKeg1(true);
      controlSpark();
      g_ctx.gasSp = SET.gas_ign;
      g_ctx.airFanHz = 12.0f;
      g_ctx.adrFanHz = 25.0f;
      setMeoGasPosition((SET.g_ign_angle / SET.g_open) * 100.0f);

      bool flame = digitalReadSafe(IN_FLAME1) == LOW;
      if (flame && !g_ctx.flame1Prev) g_ctx.flameConfirmCount++;
      g_ctx.flame1Prev = flame;
      g_ctx.flame1 = flame;

      uint32_t pilotMs = (uint32_t)(SET.t_pilot * 1000.0f);
      if (el >= pilotMs) {
        relayKeg1(false);
        relayIvn1(false); relayIvn2(false);
        if (!g_ctx.pilotClosed) {
          g_ctx.pilotClosed = true;
          g_ctx.pilotCloseAt = now;
        }
        uint32_t mconfMs = (uint32_t)(SET.t_mconf * 1000.0f);
        if (now - g_ctx.pilotCloseAt >= mconfMs) {
          if (g_ctx.flameConfirmCount >= 2) {
            setState(ST_IGN_1_OK);
          } else {
            if (g_ctx.ignAttempt < (uint8_t)SET.n_att) {
              if (el >= pilotMs + mconfMs + (uint32_t)(SET.t_retry * 1000.0f)) {
                startIgnition(g_ctx.ignAttempt + 1);
                g_ctx.stateStart = now;
              }
            } else {
              SET.ign_fail_count += 1.0f;
              saveSettings();
              alarmTrigger(AL_IGN_FAIL);
            }
          }
        }
      }
      break;
    }

    case ST_IGN_1_OK: {
      relayKeg1(false);
      relayIvn1(false); relayIvn2(false);
      if (el >= (uint32_t)(SET.t_pause_ign2 * 1000.0f)) setState(ST_PREP_IGN_2);
      break;
    }

    case ST_PREP_IGN_2: {
      if (el >= (uint32_t)(SET.t_prep * 1000.0f)) {
        startIgnition(2);
        setState(ST_IGN_2);
      }
      break;
    }

    case ST_IGN_2: {
      relayKeg2(true);
      controlSpark();
      g_ctx.gasSp = SET.gas_ign * 1.5f;
      g_ctx.airFanHz = 12.0f;
      g_ctx.adrFanHz = 25.0f;
      setMeoGasPosition((SET.g_ign_angle / SET.g_open) * 100.0f * 1.5f);

      bool flame = digitalReadSafe(IN_FLAME2) == LOW;
      if (flame && !g_ctx.flame2Prev) g_ctx.flameConfirmCount++;
      g_ctx.flame2Prev = flame;
      g_ctx.flame2 = flame;

      uint32_t pilotMs = (uint32_t)(SET.t_pilot * 1000.0f);
      if (el >= pilotMs) {
        relayKeg2(false);
        relayIvn1(false); relayIvn2(false);
        if (!g_ctx.pilotClosed) {
          g_ctx.pilotClosed = true;
          g_ctx.pilotCloseAt = now;
        }
        uint32_t mconfMs = (uint32_t)(SET.t_mconf * 1000.0f);
        if (now - g_ctx.pilotCloseAt >= mconfMs) {
          if (g_ctx.flameConfirmCount >= 2) {
            setState(ST_IGN_2_OK);
          } else {
            if (g_ctx.ignAttempt < (uint8_t)SET.n_att) {
              if (el >= pilotMs + mconfMs + (uint32_t)(SET.t_retry * 1000.0f)) {
                startIgnition(g_ctx.ignAttempt + 1);
                g_ctx.stateStart = now;
              }
            } else {
              SET.ign_fail_count += 1.0f;
              saveSettings();
              alarmTrigger(AL_IGN_FAIL);
            }
          }
        }
      }
      break;
    }

    case ST_IGN_2_OK: {
      if (el >= (uint32_t)(SET.t_after * 1000.0f)) setState(ST_WARMUP);
      break;
    }

    case ST_WARMUP: {
      if (!g_ctx.sensorGasOk || g_ctx.gasVal < SET.gas_min) {
        alarmTrigger(AL_GAS_LOST);
        break;
      }
      if (g_ctx.steamVal >= 2.00f) {
        alarmTrigger(AL_STEAM_CRIT_2);
        break;
      }
      g_ctx.gasSp = SET.gas_warmup;
      g_ctx.airSp = scaleLinear(g_ctx.gasVal, 0.0f, 1.0f, 0.05f, SET.air_max);
      g_ctx.adrSp = SET.adr_target;
      if (g_ctx.steamVal >= SET.steam_high_warn) g_ctx.buzzerPattern = 2;
      if (g_ctx.steamVal >= 1.00f) {
        g_ctx.gasSp = 0.2f;
        g_ctx.buzzerPattern = 2;
      }
      controlWater();
      if (g_ctx.steamVal >= SET.steam_target) setState(ST_RUN);
      else if (el >= (uint32_t)(SET.t_warmup * 60000.0f)) {
        g_ctx.gasSp = SET.gas_warmup_fb;
        setState(ST_RUN);
      }
      break;
    }

    case ST_RUN: {
      if (!g_ctx.sensorGasOk || g_ctx.gasVal < SET.gas_min) {
        alarmTrigger(AL_GAS_LOST);
        break;
      }
      if (g_ctx.steamVal >= 2.00f) {
        alarmTrigger(AL_STEAM_CRIT_2);
        break;
      }
      float g = pidGas.compute(SET.steam_target, g_ctx.steamVal);
      g_ctx.gasSp = constrain(g, 0.0f, SET.gas_max);
      if (g_ctx.steamVal >= 1.00f) {
        g_ctx.gasSp = min(g_ctx.gasSp, 0.2f);
        g_ctx.buzzerPattern = 2;
      }
      float a = scaleLinear(g_ctx.gasVal, 0.0f, 1.0f, 0.05f, SET.air_max);
      g_ctx.airSp = constrain(a, 0.0f, SET.air_max);
      g_ctx.adrSp = SET.adr_target;
      if (g_ctx.gasVal >= SET.gas_max) g_ctx.buzzerPattern = 2;
      if (g_ctx.gasVal >= SET.gas_high_warn) g_ctx.buzzerPattern = 2;
      if (g_ctx.steamVal >= SET.steam_high_warn) g_ctx.buzzerPattern = 2;
      if (g_ctx.waterPct < WATER_CRIT_LO_PCT || g_ctx.waterPct > WATER_CRIT_HI_PCT) g_ctx.buzzerPattern = 2;
      if (g_ctx.ftVal > FT_HIGH_WARN_C) g_ctx.buzzerPattern = 2;
      controlWater();
      if (digitalReadSafe(IN_STOP) == LOW) setState(ST_STOP_RAMP);
      break;
    }

    case ST_STOP_RAMP: {
      g_ctx.gasSp = max(0.0f, g_ctx.gasVal - SET.stop_rt * (CYCLE_MS / 1000.0f));
      if (g_ctx.gasVal <= SET.stop_th || el >= (uint32_t)(SET.t_sramp * 1000.0f)) {
        setState(ST_STOP_PURGE);
      }
      break;
    }

    case ST_STOP_PURGE: {
      relayMeoGasClose(true); relayMeoGasOpen(false);
      relayKeg1(false); relayKeg2(false);
      relayIvn1(false); relayIvn2(false);
      g_ctx.airFanHz = 50.0f;
      g_ctx.adrFanHz = 25.0f;
      relayWaterOpen(false); relayWaterClose(true);
      if (el >= (uint32_t)(SET.t_spurg * 1000.0f)) setState(ST_STOP_FIN);
      break;
    }

    case ST_STOP_FIN: {
      g_ctx.airFanHz = 0.0f;
      g_ctx.adrFanHz = 0.0f;
      if (el < 5000) {
        g_ctx.buzzerPattern = ((el / 400) % 2 == 0) ? 1 : 0;
      } else {
        g_ctx.buzzerPattern = 0;
        setState(ST_IDLE);
      }
      break;
    }

    case ST_SVC_PURGE: {
      g_ctx.airFanHz = 50.0f;
      g_ctx.adrFanHz = 25.0f;
      relayMeoGasClose(true); relayMeoGasOpen(false);
      relayWaterOpen(false); relayWaterClose(true);
      if (digitalReadSafe(IN_BTN_RESET) == LOW) setState(ST_IDLE);
      break;
    }

    case ST_SVC_AIR: {
      g_ctx.airFanHz = 12.0f;
      g_ctx.adrFanHz = 0.0f;
      if (digitalReadSafe(IN_BTN_RESET) == LOW) setState(ST_IDLE);
      break;
    }

    case ST_ALARM: {
      emergencyStop();
      g_ctx.airFanHz = 50.0f;
      g_ctx.adrFanHz = 25.0f;
      g_ctx.buzzerPattern = g_ctx.alarmMuted ? 0 : 3;
      break;
    }
  }
}