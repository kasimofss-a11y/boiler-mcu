#pragma once
#include <Arduino.h>

class PID {
public:
  float kp = 0.0f, ki = 0.0f, kd = 0.0f;
  float outMin = 0.0f, outMax = 100.0f;
  float dt = 0.1f;
  float integral = 0.0f;
  float prevErr = 0.0f;
  bool  initialized = false;
  float lastOut = 0.0f;

  PID() {}
  PID(float kp_, float ki_, float kd_, float outMin_, float outMax_, float dt_)
    : kp(kp_), ki(ki_), kd(kd_), outMin(outMin_), outMax(outMax_), dt(dt_) {}

  void setGains(float kp_, float ki_, float kd_) {
    kp = kp_; ki = ki_; kd = kd_;
  }

  float compute(float sp, float pv) {
    float err = sp - pv;
    if (!initialized) { prevErr = err; initialized = true; }
    integral += err * dt;
    float iTerm = ki * integral;
    if (iTerm > outMax) integral = outMax / (ki != 0 ? ki : 1);
    if (iTerm < outMin) integral = outMin / (ki != 0 ? ki : 1);
    float dTerm = kd * (err - prevErr) / dt;
    prevErr = err;
    float out = kp * err + ki * integral + dTerm;
    if (out > outMax) out = outMax;
    if (out < outMin) out = outMin;
    lastOut = out;
    return out;
  }

  void reset() {
    integral = 0.0f;
    prevErr = 0.0f;
    initialized = false;
    lastOut = 0.0f;
  }
};