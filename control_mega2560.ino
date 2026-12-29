#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <TFT_eSPI.h>
#include <Adafruit_MCP23X17.h>

#include "config.h"
#include "pid.h"
#include "menu.h"
#include "state_machine.h"
#include "screens.h"
#include "logs.h"
#include "bt_protocol.h"

RTC_DS3231 rtc;
TFT_eSPI tft = TFT_eSPI();
Adafruit_MCP23X17 mcpRelay;
Adafruit_MCP23X17 mcpInput;
Adafruit_MCP23X17 mcpRemote;

Settings SET;
MenuCtx MENU;
SystemCtx g_ctx;
PID pidAir, pidAdr, pidGas;

static uint32_t btnLastChange[4] = {0,0,0,0};
static bool btnStable[4] = {true,true,true,true};
static bool btnLongActive = false;
static uint32_t btnLongStart = 0;

void tcaSelect(uint8_t ch) {
  if (ch > 7) return;
  Wire.beginTransmission(ADDR_TCA);
  Wire.write(1 << ch);
  Wire.endTransmission();
}

float readAs5600(uint8_t tcaCh) {
  tcaSelect(tcaCh);
  Wire.beginTransmission(ADDR_AS5600);
  Wire.write(0x0C);
  if (Wire.endTransmission() != 0) return NAN;
  if (Wire.requestFrom((uint8_t)ADDR_AS5600, (uint8_t)2) != 2) return NAN;
  uint16_t raw = ((uint16_t)Wire.read() << 8) | Wire.read();
  return (raw & 0x0FFF) * 360.0f / 4096.0f;
}

void dacWrite(uint8_t csPin, uint8_t channel, uint16_t code) {
  uint8_t cmd = (channel == 0) ? 0x18 : 0x19;
  SPI.beginTransaction(SPISettings(10000000, MSBFIRST, SPI_MODE1));
  digitalWrite(csPin, LOW);
  SPI.transfer(cmd);
  SPI.transfer((uint8_t)(code >> 8));
  SPI.transfer((uint8_t)(code & 0xFF));
  digitalWrite(csPin, HIGH);
  SPI.endTransaction();
}

void setFanDac(uint8_t cs, uint8_t ch, float hz) {
  hz = constrain(hz, 0.0f, 50.0f);
  uint16_t code = (uint16_t)(hz / 50.0f * 65535.0f);
  dacWrite(cs, ch, code);
}

void setAirDac(float hz) { setFanDac(PIN_DAC1_CS, 0, hz); }
void setAdrDac(float hz) { setFanDac(PIN_DAC2_CS, 1, hz); }

void relayWrite(uint8_t id, bool on) { mcpRelay.digitalWrite(id, on ? HIGH : LOW); }
void relayWaterOpen(bool on)  { relayWrite(REL_WATER_OPEN, on); }
void relayWaterClose(bool on) { relayWrite(REL_WATER_CLOSE, on); }
void relayKeg1(bool on)       { relayWrite(REL_KEG1, on); }
void relayKeg2(bool on)       { relayWrite(REL_KEG2, on); }
void relayIvn1(bool on)       { relayWrite(REL_IVN1, on); }
void relayIvn2(bool on)       { relayWrite(REL_IVN2, on); }
void relayMeoWaterOpen(bool on)  { relayWrite(REL_MEO_W_OPEN, on); }
void relayMeoWaterClose(bool on) { relayWrite(REL_MEO_W_CLOSE, on); }
void relayMeoGasOpen(bool on)    { relayWrite(REL_MEO_G_OPEN, on); }
void relayMeoGasClose(bool on)   { relayWrite(REL_MEO_G_CLOSE, on); }

void buzzer(bool on) { mcpInput.digitalWrite(OUT_BUZZER, on ? HIGH : LOW); }

bool digitalReadSafe(uint8_t id) {
  if (id <= 9) return mcpInput.digitalRead(id) ? HIGH : LOW;
  return HIGH;
}

void handleButtons() {
  uint8_t pins[4] = {IN_BTN_RESET, IN_BTN_SCREEN, IN_BTN_PLUS, IN_BTN_MINUS};
  uint32_t now = millis();
  for (int i = 0; i < 4; i++) {
    bool raw = (mcpInput.digitalRead(pins[i]) == LOW);
    if (raw != btnStable[i] && (now - btnLastChange[i] > 50)) {
      btnLastChange[i] = now;
      btnStable[i] = raw;
      if (raw) {
        if (MENU.mode == MENU_CLOSED) {
          if (i == 0) {
            if (g_ctx.state == ST_ALARM) {
              if (!g_ctx.alarmMuted) g_ctx.alarmMuted = true;
              else { g_ctx.alarmCode = AL_NONE; g_ctx.alarmMuted = false; setState(ST_IDLE); }
            } else {
              g_ctx.buzzerPattern = 0;
            }
          }
        } else {
          if (i == 0) menuSelect();
          else if (i == 1) menuNext();
          else if (i == 2) menuPlus();
          else if (i == 3) menuMinus();
        }
      }
    }
  }

  bool resetHold = (mcpInput.digitalRead(IN_BTN_RESET) == LOW);
  bool screenHold = (mcpInput.digitalRead(IN_BTN_SCREEN) == LOW);
  if (resetHold && screenHold) {
    if (!btnLongActive) {
      if (btnLongStart == 0) btnLongStart = now;
      if (now - btnLongStart >= 3000) {
        btnLongActive = true;
        if (MENU.mode == MENU_CLOSED) menuOpen();
        else MENU.mode = MENU_CLOSED;
      }
    }
  } else {
    if (!resetHold && !screenHold) {
      btnLongActive = false;
      btnLongStart = 0;
    }
  }
}

void readSensors() {
  float vg = readAdcVoltage(AIN_GAS);
  if (vg > 0.05f) g_ctx.gasVal = readSensor(vg, RANGE_GAS_LOW, RANGE_GAS_HIGH) + SET.g_off;
  float va = readAdcVoltage(AIN_AIR);
  if (va > 0.05f) g_ctx.airVal = readSensor(va, RANGE_AIR_LOW, RANGE_AIR_HIGH) + SET.a_off;
  float vr = readAdcVoltage(AIN_ADR);
  if (vr > 0.05f) g_ctx.adrVal = readSensor(vr, RANGE_ADR_LOW, RANGE_ADR_HIGH) + SET.adr_off;
  float vs = readAdcVoltage(AIN_STEAM);
  if (vs > 0.05f) g_ctx.steamVal = readSensor(vs, RANGE_STEAM_LOW, RANGE_STEAM_HIGH) + SET.stm_off;
  float vwt = readAdcVoltage(AIN_WT);
  if (vwt > 0.05f) g_ctx.wtVal = readSensor(vwt, RANGE_WT_LOW, RANGE_WT_HIGH) + SET.wt_off;
  float vft = readAdcVoltage(AIN_FT);
  if (vft > 0.05f) g_ctx.ftVal = readSensor(vft, RANGE_FT_LOW, RANGE_FT_HIGH) + SET.ft_off;
  checkSensors();
}

void readWaterLevel() {
  tcaSelect(TCA_CH_MCP);
  mcpRemote.digitalWrite(MOSFET_BODY, HIGH);
  delay(10);
  uint8_t cnt = 0;
  for (uint8_t i = 0; i < 10; i++) {
    if (mcpRemote.digitalRead(i) == LOW) cnt++;
  }
  mcpRemote.digitalWrite(MOSFET_BODY, LOW);
  g_ctx.waterPct = cnt * 10.0f;
}

void setMeoGasPosition(float pct) {
  if (!g_ctx.meoGasOnline) return;
  pct = constrain(pct, 0.0f, 100.0f);
  float diff = pct - g_ctx.meoGasPct;
  if (fabs(diff) < SET.meo_db) {
    relayMeoGasOpen(false);
    relayMeoGasClose(false);
    g_ctx.meoGasMoving = false;
    return;
  }
  if (diff > 0) {
    relayMeoGasClose(false);
    relayMeoGasOpen(true);
  } else {
    relayMeoGasOpen(false);
    relayMeoGasClose(true);
  }
  if (!g_ctx.meoGasMoving) {
    g_ctx.meoGasMoving = true;
    g_ctx.meoGasMoveStart = millis();
    g_ctx.meoGasStartAngle = g_ctx.meoGasAngle;
  }
}

void setMeoWaterPosition(float pct) {
  pct = constrain(pct, 0.0f, 100.0f);
  float diff = pct - g_ctx.meoWaterPct;
  if (fabs(diff) < SET.meo_db) {
    relayMeoWaterOpen(false);
    relayMeoWaterClose(false);
    return;
  }
  if (diff > 0) {
    relayMeoWaterClose(false);
    relayMeoWaterOpen(true);
  } else {
    relayMeoWaterOpen(false);
    relayMeoWaterClose(true);
  }
}

void checkMeoTimeout() {
  if (g_ctx.meoGasMoving) {
    uint32_t maxMs = (uint32_t)(SET.meo_max_move * 1000.0f);
    if (millis() - g_ctx.meoGasMoveStart >= maxMs) {
      if (fabs(g_ctx.meoGasAngle - g_ctx.meoGasStartAngle) < SET.meo_db) {
        relayMeoGasOpen(false);
        relayMeoGasClose(false);
        g_ctx.meoGasMoving = false;
        g_ctx.buzzerPattern = 2;
        logEvent("WARN", "MEO_STUCK");
      }
    }
  }
}

void applyOutputs() {
  setAirDac(g_ctx.airFanHz);
  setAdrDac(g_ctx.adrFanHz);

  switch (g_ctx.buzzerPattern) {
    case 0: buzzer(false); break;
    case 1: buzzer((millis() % 1000) < 400); break;
    case 2: buzzer((millis() % 1000) < 800); break;
    case 3: buzzer(true); break;
  }

  if (g_ctx.state == ST_RUN || g_ctx.state == ST_WARMUP) {
    float airHz = pidAir.compute(g_ctx.airSp, g_ctx.airVal);
    g_ctx.airFanHz = constrain(airHz, 0.0f, 50.0f);
    float adrHz = pidAdr.compute(SET.adr_target, g_ctx.adrVal);
    g_ctx.adrFanHz = constrain(adrHz, 0.0f, 50.0f);
  }

  if (g_ctx.state == ST_IDLE || g_ctx.state == ST_ALARM || g_ctx.state == ST_STOP_RAMP || g_ctx.state == ST_STOP_PURGE || g_ctx.state == ST_STOP_FIN) {
    setMeoGasPosition(0.0f);
    setMeoWaterPosition(0.0f);
  } else if (g_ctx.state == ST_VENTILATION || g_ctx.state == ST_VENT_FINISH || g_ctx.state == ST_PREP_IGN_1 || g_ctx.state == ST_PREP_IGN_2) {
    setMeoGasPosition(0.0f);
    setMeoWaterPosition(g_ctx.waterValveState == 1 ? 100.0f : 0.0f);
  } else if (g_ctx.state == ST_IGN_1 || g_ctx.state == ST_IGN_2) {
    float ignPct = (SET.g_ign_angle / SET.g_open) * 100.0f;
    setMeoGasPosition(ignPct);
  } else if (g_ctx.state == ST_WARMUP || g_ctx.state == ST_RUN) {
    float gasPct = (g_ctx.gasSp / SET.gas_max) * 100.0f;
    setMeoGasPosition(gasPct);
    setMeoWaterPosition(g_ctx.waterValveState == 1 ? 100.0f : 0.0f);
  }
  checkMeoTimeout();
}

void setup() {
  Serial.begin(115200);
  Serial1.begin(115200);
  Wire.begin();
  SPI.begin();

  if (!SD.begin(PIN_SD_CS)) Serial.println(F("SD init failed"));
  if (!rtc.begin()) Serial.println(F("RTC init failed"));

  if (!mcpRelay.begin_I2C(ADDR_MCP1)) {
    Serial.println(F("MCP1 init failed"));
  } else {
    for (int i = 0; i < 12; i++) mcpRelay.pinMode(i, OUTPUT);
    for (int i = 0; i < 12; i++) mcpRelay.digitalWrite(i, LOW);
  }

  if (!mcpInput.begin_I2C(ADDR_MCP2)) {
    Serial.println(F("MCP2 init failed"));
  } else {
    for (int i = 0; i < 8; i++) mcpInput.pinMode(i, INPUT_PULLUP);
    mcpInput.pinMode(8, INPUT_PULLUP);
    mcpInput.pinMode(9, OUTPUT);
    mcpInput.digitalWrite(9, LOW);
  }

  tcaSelect(TCA_CH_MCP);
  if (!mcpRemote.begin_I2C(ADDR_MCP_REMOTE)) {
    Serial.println(F("MCP remote init failed"));
  } else {
    for (int i = 0; i < 10; i++) mcpRemote.pinMode(i, INPUT_PULLUP);
    mcpRemote.pinMode(MOSFET_BODY, OUTPUT);
    mcpRemote.digitalWrite(MOSFET_BODY, LOW);
  }
  tcaSelect(0);

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);

  loadSettings();

  pidAir = PID(SET.air_kp, SET.air_ki, SET.air_kd, 0.0f, 50.0f, CYCLE_MS / 1000.0f);
  pidAdr = PID(SET.adr_kp, SET.adr_ki, SET.adr_kd, 0.0f, 50.0f, CYCLE_MS / 1000.0f);
  pidGas = PID(SET.gas_kp, SET.gas_ki, 0.0f, 0.0f, SET.gas_max, CYCLE_MS / 1000.0f);

  setState(ST_IDLE);
  logEvent("BOOT", "SYSTEM_START");

  g_ctx.lastFastTick = millis();
  g_ctx.lastScreenTick = millis();
  g_ctx.lastLogTick = millis();
}

void loop() {
  uint32_t now = millis();
  if (now - g_ctx.lastFastTick >= CYCLE_MS) {
    g_ctx.lastFastTick = now;
    readSensors();
    readWaterLevel();
    checkAs5600();
    tickStateMachine();
    handleButtons();
    handleBluetooth();
    menuTick();
    applyOutputs();

    if (g_ctx.state == ST_RUN || g_ctx.state == ST_WARMUP) {
      g_ctx.runTimeSec++;
      if (g_ctx.runTimeSec >= 3600) {
        g_ctx.runTimeSec = 0;
        SET.run_time_h += 1.0f;
        if (SET.run_time_h >= 24.0f) {
          SET.run_time_h = 0.0f;
          SET.run_time_d += 1.0f;
        }
        saveSettings();
      }
    }
  }

  if (now - g_ctx.lastLogTick >= (uint32_t)(SET.log_int * 60000.0f)) {
    g_ctx.lastLogTick = now;
    logStatus();
  }

  if (now - g_ctx.lastScreenTick >= SCREEN_MS) {
    g_ctx.lastScreenTick = now;
    drawScreen();
  }
}