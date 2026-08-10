#pragma once

#include <stdint.h>

enum class FillState { BOOT_SAFE, IDLE_FULL, FILLING, LOCKOUT_TIMEOUT };

struct ControllerConfig {
  uint32_t bootDelayMs;
  uint32_t sensorStableMs;
  uint32_t maxFillTimeMs;
};

class WaterController {
 public:
  explicit WaterController(ControllerConfig config) : config_(config) {}

  void begin(bool sensorFull, uint32_t nowMs) {
    state_ = FillState::BOOT_SAFE;
    rawFull_ = sensorFull;
    stableFull_ = sensorFull;
    rawChangedAtMs_ = nowMs;
    stateChangedAtMs_ = nowMs;
  }

  FillState update(bool sensorFull, bool resetRequested, uint32_t nowMs) {
    if (sensorFull != rawFull_) {
      rawFull_ = sensorFull;
      rawChangedAtMs_ = nowMs;
    }
    if (elapsed(nowMs, rawChangedAtMs_) >= config_.sensorStableMs) {
      stableFull_ = rawFull_;
    }

    if (state_ == FillState::BOOT_SAFE) {
      if (elapsed(nowMs, stateChangedAtMs_) >= config_.bootDelayMs &&
          elapsed(nowMs, rawChangedAtMs_) >= config_.sensorStableMs) {
        transition(stableFull_ ? FillState::IDLE_FULL : FillState::FILLING, nowMs);
      }
    } else if (state_ == FillState::IDLE_FULL) {
      if (!stableFull_) transition(FillState::FILLING, nowMs);
    } else if (state_ == FillState::FILLING) {
      if (stableFull_) {
        transition(FillState::IDLE_FULL, nowMs);
      } else if (elapsed(nowMs, stateChangedAtMs_) >= config_.maxFillTimeMs) {
        transition(FillState::LOCKOUT_TIMEOUT, nowMs);
      }
    } else if (state_ == FillState::LOCKOUT_TIMEOUT && resetRequested) {
      transition(stableFull_ ? FillState::IDLE_FULL : FillState::FILLING, nowMs);
    }
    return state_;
  }

  FillState state() const { return state_; }
  bool valveOpen() const { return state_ == FillState::FILLING; }

 private:
  static uint32_t elapsed(uint32_t now, uint32_t then) { return now - then; }

  void transition(FillState next, uint32_t nowMs) {
    if (next == state_) return;
    state_ = next;
    stateChangedAtMs_ = nowMs;
  }

  ControllerConfig config_;
  FillState state_ = FillState::BOOT_SAFE;
  bool rawFull_ = false;
  bool stableFull_ = false;
  uint32_t rawChangedAtMs_ = 0;
  uint32_t stateChangedAtMs_ = 0;
};

