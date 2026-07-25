#include "communication.h"

#include <ArduinoJson.h>

#include "config.h"
#include "debug_log.h"

namespace {

void setSensorNumber(JsonObject& object, const char* key, const SensorState& sensor, bool humidity) {
  if (!sensor.valid) {
    object[key] = nullptr;
    return;
  }

  object[key] = humidity ? sensor.humidity : sensor.temperature;
}

void setSensorError(JsonObject object, const SensorState& sensor) {
  object[sensor.jsonKey] = Config::sensorErrorToString(sensor.errorReason);
}

}  // namespace

void CommunicationManager::begin() {
  Serial2.begin(Config::UART_BAUDRATE, SERIAL_8N1, Config::PIN_UART_RX, Config::PIN_UART_TX);
  m_rxBuffer.reserve(Config::MAX_UART_LINE_LENGTH);

  debugLogf(
      DEBUG_UART,
      "UART",
      "Serial2 started baud=%lu rx=%u tx=%u",
      static_cast<unsigned long>(Config::UART_BAUDRATE),
      Config::PIN_UART_RX,
      Config::PIN_UART_TX);
}

void CommunicationManager::update(SystemState& state) {
  processIncoming(state);

  if (state.nowMs - m_lastStatusMs >= Config::UART_STATUS_INTERVAL_MS) {
    sendStatus(state);
    m_lastStatusMs = state.nowMs;
  }
}

void CommunicationManager::processIncoming(SystemState& state) {
  while (Serial2.available() > 0) {
    const char ch = static_cast<char>(Serial2.read());

    if (ch == '\r') {
      continue;
    }

    if (m_discardingLine) {
      if (ch == '\n') {
        m_discardingLine = false;
      }
      continue;
    }

    if (ch == '\n') {
      if (m_rxBuffer.length() > 0) {
        handleLine(m_rxBuffer, state);
        m_rxBuffer = "";
      }
      continue;
    }

    if (m_rxBuffer.length() >= Config::MAX_UART_LINE_LENGTH) {
      debugLog(DEBUG_UART, "UART", "RX line dropped due to length overflow");
      m_rxBuffer = "";
      m_discardingLine = true;
      continue;
    }

    m_rxBuffer += ch;
  }
}

void CommunicationManager::handleLine(const String& line, SystemState& state) {
  StaticJsonDocument<256> doc;
  const DeserializationError error = deserializeJson(doc, line);

  if (error) {
    debugLogf(DEBUG_UART, "UART", "Invalid JSON command: %s", error.c_str());
    debugLogf(DEBUG_UART_VERBOSE, "UART", "Invalid JSON raw: %s", line.c_str());
    return;
  }

  const String type = doc["type"] | "";
  if (!type.equalsIgnoreCase("cmd")) {
    debugLogf(DEBUG_UART_VERBOSE, "UART", "Ignored RX type=%s", type.c_str());
    return;
  }

  const char* modeText = "-";
  int fanPwm = -1;
  const char* buzzerText = "-";

  if (doc["mode"].is<const char*>()) {
    OperationMode mode = OperationMode::Auto;
    if (Config::tryParseMode(String(doc["mode"].as<const char*>()), mode) && mode != OperationMode::Emergency) {
      state.pendingCommand.hasMode = true;
      state.pendingCommand.mode = mode;
      modeText = Config::modeToLabel(mode);
    }
  }

  if (doc["fan_pwm"].is<int>()) {
    state.pendingCommand.hasManualPwm = true;
    state.pendingCommand.manualPwm = Config::clampPercent(doc["fan_pwm"].as<int>());
    fanPwm = state.pendingCommand.manualPwm;
  }

  if (doc["buzzer"].is<const char*>()) {
    const String buzzerCommand = doc["buzzer"].as<const char*>();
    buzzerText = buzzerCommand.c_str();
    if (buzzerCommand.equalsIgnoreCase("mute")) {
      state.pendingCommand.buzzer = BuzzerCommand::Mute;
    } else if (buzzerCommand.equalsIgnoreCase("unmute")) {
      state.pendingCommand.buzzer = BuzzerCommand::Unmute;
    }
  }

  debugLogf(DEBUG_UART, "UART", "RX command mode=%s fan_pwm=%d buzzer=%s", modeText, fanPwm, buzzerText);
  debugLogf(DEBUG_UART_VERBOSE, "UART", "RX raw: %s", line.c_str());
}

void CommunicationManager::sendStatus(const SystemState& state) {
  StaticJsonDocument<1024> doc;
  JsonObject root = doc.to<JsonObject>();

  root["type"] = "status";
  root["mode"] = Config::modeToString(state.effectiveMode);
  setSensorNumber(root, "rack_top", state.rackTop, false);
  setSensorNumber(root, "rack_mid", state.rackMid, false);
  setSensorNumber(root, "rack_bottom", state.rackBottom, false);
  setSensorNumber(root, "topspace", state.topSpace, false);
  setSensorNumber(root, "room", state.room, false);
  setSensorNumber(root, "box", state.box, false);
  setSensorNumber(root, "rh_top", state.rackTop, true);
  setSensorNumber(root, "rh_mid", state.rackMid, true);
  setSensorNumber(root, "rh_bottom", state.rackBottom, true);
  setSensorNumber(root, "rh_topspace", state.topSpace, true);
  setSensorNumber(root, "rh_room", state.room, true);
  root["fan_pwm"] = state.fans.mainPwmPercent;
  root["fan_rpm"] = state.fans.rpm;
  root["boxfan_pwm"] = state.fans.boxPwmPercent;
  root["alarm"] = state.alarms.active;
  root["alarm_type"] = Config::alarmToString(state.alarms.type);
  root["buzzer_muted"] = state.alarms.muted;

  if (state.errorMessage.isEmpty()) {
    root["error"] = nullptr;
  } else {
    root["error"] = state.errorMessage;
  }

  JsonObject sensorErrors = root.createNestedObject("sensor_errors");
  setSensorError(sensorErrors, state.rackTop);
  setSensorError(sensorErrors, state.rackMid);
  setSensorError(sensorErrors, state.rackBottom);
  setSensorError(sensorErrors, state.topSpace);
  setSensorError(sensorErrors, state.room);
  setSensorError(sensorErrors, state.box);

  serializeJson(doc, Serial2);
  Serial2.println();

  debugLogf(
      DEBUG_UART,
      "UART",
      "TX status sent mode=%s alarm=%s fan_pwm=%u rpm=%lu",
      Config::modeToLabel(state.effectiveMode),
      Config::alarmToLabel(state.alarms.type),
      state.fans.mainPwmPercent,
      static_cast<unsigned long>(state.fans.rpm));

  if (Config::DEBUG_ENABLED && Config::DEBUG_UART_VERBOSE) {
    String payload;
    serializeJson(doc, payload);
    DebugLog::logf("UART", "TX raw: %s", payload.c_str());
  }
}
