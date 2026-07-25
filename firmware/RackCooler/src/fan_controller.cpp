#include "fan_controller.h"

#include <cmath>

#include "config.h"
#include "debug_log.h"

FanController* FanController::s_instance = nullptr;

void IRAM_ATTR FanController::onTachPulse() {
  if (s_instance != nullptr) {
    s_instance->m_tachPulseCount++;
  }
}

void FanController::begin() {
  s_instance = this;
  m_lastRpmSampleMs = millis();

  ledcSetup(Config::MAIN_FAN_PWM_CHANNEL, Config::MAIN_FAN_PWM_FREQUENCY_HZ, Config::PWM_RESOLUTION_BITS);
  ledcAttachPin(Config::PIN_FAN_PWM, Config::MAIN_FAN_PWM_CHANNEL);

  ledcSetup(Config::BOX_FAN_PWM_CHANNEL, Config::BOX_FAN_PWM_FREQUENCY_HZ, Config::PWM_RESOLUTION_BITS);
  ledcAttachPin(Config::PIN_BOX_FAN, Config::BOX_FAN_PWM_CHANNEL);

  pinMode(Config::PIN_FAN_TACH, INPUT);
  attachInterrupt(digitalPinToInterrupt(Config::PIN_FAN_TACH), FanController::onTachPulse, FALLING);

  setMainFanPwmPercent(0);
  setBoxFanPwmPercent(0);
}

void FanController::update(SystemState& state) {
  updateRpm(state);

  const uint8_t mainRequestedPwm = computeMainFanPwm(state);
  const uint8_t mainPwm = Config::clampPercent(mainRequestedPwm);
  const uint8_t boxPwm = computeBoxFanPwm(state);
  const uint8_t mainInvertedHardwarePercent = invertMainFanPercentForHardware(mainPwm);
  const uint16_t mainRawLedcDuty = percentToDuty(mainInvertedHardwarePercent);

  setMainFanPwmPercent(mainPwm);
  setBoxFanPwmPercent(boxPwm);

  state.fans.mainRequestedPwmPercent = mainRequestedPwm;
  state.fans.mainPwmPercent = mainPwm;
  state.fans.mainInvertedHardwarePercent = mainInvertedHardwarePercent;
  state.fans.mainRawLedcDuty = mainRawLedcDuty;
  state.fans.boxPwmPercent = boxPwm;

  updateFailureState(state);

  debugLogf(
      DEBUG_FANS,
      "FAN",
      "selected=%s effective=%s control_temp=%0.2f curve=%s requested_percent=%u effective_percent=%u inverted_hw_percent=%u raw_ledc_duty=%u rpm=%lu box_curve=%s box_pwm=%u timer=%s fan_failure=%s",
      Config::modeToLabel(state.selectedMode),
      Config::modeToLabel(state.effectiveMode),
      state.controlTemp,
      state.fans.mainCurveName,
      state.fans.mainRequestedPwmPercent,
      state.fans.mainPwmPercent,
      state.fans.mainInvertedHardwarePercent,
      state.fans.mainRawLedcDuty,
      static_cast<unsigned long>(state.fans.rpm),
      state.fans.boxCurveName,
      state.fans.boxPwmPercent,
      state.fans.failureTimerActive ? "true" : "false",
      state.fans.failure ? "true" : "false");
}

void FanController::setMainFanPwmPercent(uint8_t percent) {
  const uint8_t effectivePercent = Config::clampPercent(percent);
  const uint8_t invertedHardwarePercent = invertMainFanPercentForHardware(effectivePercent);
  ledcWrite(Config::MAIN_FAN_PWM_CHANNEL, percentToDuty(invertedHardwarePercent));
}

void FanController::setBoxFanPwmPercent(uint8_t percent) {
  ledcWrite(Config::BOX_FAN_PWM_CHANNEL, percentToDuty(percent));
}

uint8_t FanController::computeMainFanPwm(SystemState& state) {
  if (state.forceEmergency || state.effectiveMode == OperationMode::Emergency) {
    m_mainStage = 4;
    state.fans.mainCurveName = "FAILSAFE_EMERGENCY";
    return 100;
  }

  if (!std::isnan(state.controlTemp) && state.selectedMode != m_lastCurveMode) {
    switch (state.selectedMode) {
      case OperationMode::Auto:
        m_mainStage = resolveStage(state.controlTemp, Config::AUTO_BOUNDARIES_C, 4);
        break;
      case OperationMode::Silent:
        m_mainStage = resolveStage(state.controlTemp, Config::SILENT_BOUNDARIES_C, 4);
        break;
      case OperationMode::Performance:
        m_mainStage = resolveStage(state.controlTemp, Config::PERFORMANCE_BOUNDARIES_C, 4);
        break;
      case OperationMode::Manual:
      case OperationMode::Emergency:
        break;
    }
  }

  m_lastCurveMode = state.selectedMode;

  if (state.selectedMode == OperationMode::Manual) {
    state.fans.mainCurveName = "MANUAL";
    return Config::clampPercent(state.manualFanPwm);
  }

  if (std::isnan(state.controlTemp)) {
    state.fans.mainCurveName = "FAILSAFE_SENSOR";
    return 100;
  }

  switch (state.selectedMode) {
    case OperationMode::Auto:
      state.fans.mainCurveName = "AUTO";
      return applyCurveWithHysteresis(
          state.controlTemp,
          Config::AUTO_BOUNDARIES_C,
          Config::AUTO_OUTPUTS_PERCENT,
          4,
          m_mainStage,
          Config::FAN_CURVE_HYSTERESIS_C);
    case OperationMode::Silent:
      state.fans.mainCurveName = "SILENT";
      return applyCurveWithHysteresis(
          state.controlTemp,
          Config::SILENT_BOUNDARIES_C,
          Config::SILENT_OUTPUTS_PERCENT,
          4,
          m_mainStage,
          Config::FAN_CURVE_HYSTERESIS_C);
    case OperationMode::Performance:
      state.fans.mainCurveName = "PERFORMANCE";
      return applyCurveWithHysteresis(
          state.controlTemp,
          Config::PERFORMANCE_BOUNDARIES_C,
          Config::PERFORMANCE_OUTPUTS_PERCENT,
          4,
          m_mainStage,
          Config::FAN_CURVE_HYSTERESIS_C);
    case OperationMode::Manual:
      state.fans.mainCurveName = "MANUAL";
      return Config::clampPercent(state.manualFanPwm);
    case OperationMode::Emergency:
      state.fans.mainCurveName = "FAILSAFE_EMERGENCY";
      return 100;
  }

  state.fans.mainCurveName = "FAILSAFE_UNKNOWN";
  return 100;
}

uint8_t FanController::computeBoxFanPwm(SystemState& state) {
  if (!state.box.valid) {
    m_boxStage = 3;
    state.fans.boxCurveName = "BOX_FAILSAFE";
    return 100;
  }

  state.fans.boxCurveName = "BOX_CURVE";
  return applyCurveWithHysteresis(
      state.box.temperature,
      Config::BOX_FAN_BOUNDARIES_C,
      Config::BOX_FAN_OUTPUTS_PERCENT,
      3,
      m_boxStage,
      Config::BOX_FAN_HYSTERESIS_C);
}

void FanController::updateRpm(SystemState& state) {
  const uint32_t nowMs = state.nowMs;
  const uint32_t elapsedMs = nowMs - m_lastRpmSampleMs;

  if (elapsedMs == 0) {
    return;
  }

  noInterrupts();
  const uint32_t pulses = m_tachPulseCount;
  m_tachPulseCount = 0;
  interrupts();

  const float revolutions = static_cast<float>(pulses) / Config::TACH_PULSES_PER_REVOLUTION;
  const float elapsedMinutes = static_cast<float>(elapsedMs) / 60000.0f;
  const uint32_t measuredRpm =
      elapsedMinutes > 0.0f ? static_cast<uint32_t>(revolutions / elapsedMinutes) : 0;

  m_lastRpmSampleMs = nowMs;

  // Ignore implausible samples that typically come from tach line noise.
  if (measuredRpm > 4000) {
    return;
  }

  state.fans.rpm = measuredRpm;
}

void FanController::updateFailureState(SystemState& state) {
  if (state.bootSequenceActive) {
    state.fans.failure = false;
    state.fans.failureTimerActive = false;
    state.fans.commandAboveThresholdSinceMs = 0;
    return;
  }

  if (state.fans.mainPwmPercent > Config::FAN_FAILURE_MIN_COMMAND_PERCENT) {
    if (state.fans.rpm > 0) {
      state.fans.commandAboveThresholdSinceMs = 0;
      state.fans.failure = false;
      state.fans.failureTimerActive = false;
      return;
    }

    if (state.fans.commandAboveThresholdSinceMs == 0) {
      state.fans.commandAboveThresholdSinceMs = state.nowMs;
    }

    state.fans.failureTimerActive = true;

    if (state.nowMs - state.fans.commandAboveThresholdSinceMs >= Config::FAN_FAILURE_TIMEOUT_MS) {
      state.fans.failure = true;
    }

    return;
  }

  state.fans.commandAboveThresholdSinceMs = 0;
  state.fans.failure = false;
  state.fans.failureTimerActive = false;
}

uint8_t FanController::applyCurveWithHysteresis(
    float temperature,
    const float* boundaries,
    const uint8_t* outputs,
    size_t boundaryCount,
    uint8_t& currentStage,
    float hysteresis) {
  if (std::isnan(temperature)) {
    currentStage = boundaryCount;
    return outputs[currentStage];
  }

  while (currentStage < boundaryCount && temperature >= boundaries[currentStage]) {
    currentStage++;
  }

  while (currentStage > 0 && temperature < (boundaries[currentStage - 1] - hysteresis)) {
    currentStage--;
  }

  return outputs[currentStage];
}

uint8_t FanController::resolveStage(float temperature, const float* boundaries, size_t boundaryCount) const {
  if (std::isnan(temperature)) {
    return static_cast<uint8_t>(boundaryCount);
  }

  uint8_t stage = 0;
  while (stage < boundaryCount && temperature >= boundaries[stage]) {
    stage++;
  }

  return stage;
}

uint8_t FanController::invertMainFanPercentForHardware(uint8_t percent) const {
  const uint8_t clamped = Config::clampPercent(percent);
  return static_cast<uint8_t>(100U - clamped);
}

uint16_t FanController::percentToDuty(uint8_t percent) const {
  const uint8_t clamped = Config::clampPercent(percent);
  return static_cast<uint16_t>((static_cast<uint32_t>(clamped) * Config::PWM_MAX_DUTY) / 100U);
}
