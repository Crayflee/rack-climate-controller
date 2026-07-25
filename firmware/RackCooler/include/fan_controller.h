#pragma once

#include "state.h"

class FanController {
 public:
  void begin();
  void update(SystemState& state);

  void setMainFanPwmPercent(uint8_t percent);
  void setBoxFanPwmPercent(uint8_t percent);

 private:
  static void IRAM_ATTR onTachPulse();
  static FanController* s_instance;

  uint8_t computeMainFanPwm(SystemState& state);
  uint8_t computeBoxFanPwm(SystemState& state);
  void updateRpm(SystemState& state);
  void updateFailureState(SystemState& state);
  uint8_t applyCurveWithHysteresis(
      float temperature,
      const float* boundaries,
      const uint8_t* outputs,
      size_t boundaryCount,
      uint8_t& currentStage,
      float hysteresis);
  uint8_t resolveStage(
      float temperature,
      const float* boundaries,
      size_t boundaryCount) const;
  uint8_t invertMainFanPercentForHardware(uint8_t percent) const;
  uint16_t percentToDuty(uint8_t percent) const;

  volatile uint32_t m_tachPulseCount = 0;
  uint32_t m_lastRpmSampleMs = 0;
  uint8_t m_mainStage = 0;
  uint8_t m_boxStage = 0;
  OperationMode m_lastCurveMode = OperationMode::Auto;
};
