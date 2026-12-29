#pragma once
#include <Arduino.h>

// ==================== ПИНЫ ====================
#define PIN_SDA 20
#define PIN_SCL 21

// SPI
#define PIN_TFT_CS   49
#define PIN_TFT_DC   44
#define PIN_TFT_RST  45
#define PIN_SD_CS    48
#define PIN_DAC1_CS  46
#define PIN_DAC2_CS  47
#define PIN_SS       53

// Bluetooth
#define PIN_BT_TX 18
#define PIN_BT_RX 19

// Аналоговые входы
#define AIN_GAS    A0
#define AIN_AIR    A1
#define AIN_ADR    A2
#define AIN_STEAM  A3
#define AIN_WT     A6
#define AIN_FT     A7

// ==================== АДРЕСА I2C ====================
#define ADDR_RTC        0x68
#define ADDR_TCA        0x70
#define ADDR_MCP1       0x21
#define ADDR_MCP2       0x22
#define ADDR_MCP_REMOTE 0x20
#define ADDR_AS5600     0x36

// Каналы TCA
#define TCA_CH_WATER  0
#define TCA_CH_GAS    1
#define TCA_CH_MCP    2

// ==================== MCP 0x21 (реле) ====================
#define REL_WATER_OPEN   0
#define REL_WATER_CLOSE  1
#define REL_KEG1         2
#define REL_KEG2         3
#define REL_IVN1         4
#define REL_IVN2         5
#define REL_MEO_W_OPEN   6
#define REL_MEO_W_CLOSE  7
#define REL_MEO_G_OPEN   8
#define REL_MEO_G_CLOSE  9
#define REL_RESERVE1     10
#define REL_RESERVE2     11

// ==================== MCP 0x22 (входы) ====================
#define IN_START         0
#define IN_STOP          1
#define IN_EXT_ALARM     2
#define IN_BTN_RESET     3
#define IN_BTN_SCREEN    4
#define IN_BTN_PLUS      5
#define IN_BTN_MINUS     6
#define IN_FLAME1        7
#define IN_FLAME2        8
#define OUT_BUZZER       9

// ==================== MCP 0x20 (уровнемер) ====================
#define ELECTRODE_1  0
#define ELECTRODE_2  1
#define ELECTRODE_3  2
#define ELECTRODE_4  3
#define ELECTRODE_5  4
#define ELECTRODE_6  5
#define ELECTRODE_7  6
#define ELECTRODE_8  7
#define ELECTRODE_9  8
#define ELECTRODE_10 9
#define MOSFET_BODY  10

// ==================== ДИАПАЗОНЫ ====================
#define RANGE_GAS_LOW     0.0f
#define RANGE_GAS_HIGH    1.0f
#define RANGE_AIR_LOW     0.0f
#define RANGE_AIR_HIGH    1.0f
#define RANGE_ADR_LOW    -250.0f
#define RANGE_ADR_HIGH   +250.0f
#define RANGE_STEAM_LOW   0.0f
#define RANGE_STEAM_HIGH  2.5f
#define RANGE_WT_LOW      0.0f
#define RANGE_WT_HIGH     200.0f
#define RANGE_FT_LOW      0.0f
#define RANGE_FT_HIGH     600.0f

// ==================== ТАЙМИНГИ ====================
#define CYCLE_MS    100
#define SCREEN_MS   200

// ==================== EEPROM ====================
#define EEPROM_MAGIC 0xAA55
#define EEPROM_ADDR  0

// ==================== АВАРИЙНЫЕ КОНСТАНТЫ ====================
#define WATER_VALVE_TIMEOUT_MS  5000
#define AS5600_ERR_LIMIT        10
#define FT_HIGH_WARN_C          200.0f
#define WATER_CRIT_LO_PCT       10.0f
#define WATER_CRIT_HI_PCT       100.0f

// ==================== ХЕЛПЕРЫ ====================
inline float scaleLinear(float v, float vmin, float vmax, float out_min, float out_max) {
  return out_min + (v - vmin) * (out_max - out_min) / (vmax - vmin);
}

inline float readAdcVoltage(uint8_t pin) {
  return analogRead(pin) * 5.0f / 1023.0f;
}

inline bool sensorConnected(uint8_t pin) {
  return readAdcVoltage(pin) > 0.05f;
}

inline float readSensor(float v, float low, float high) {
  return scaleLinear(v, 0.0f, 5.0f, low, high);
}