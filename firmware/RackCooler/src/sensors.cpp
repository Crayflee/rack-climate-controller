#include "sensors.h"

#include <cmath>

#include <Wire.h>

#include "config.h"
#include "debug_log.h"

namespace {

void setSensorInvalid(
    SensorState& sensor,
    uint32_t nowMs,
    bool hasHumidity,
    SensorErrorReason reason,
    bool connected,
    float temperature = NAN,
    float humidity = NAN) {
  sensor.temperature = temperature;
  sensor.humidity = humidity;
  sensor.valid = false;
  sensor.connected = connected;
  sensor.hasHumidity = hasHumidity;
  sensor.errorReason = reason;
  sensor.lastUpdateMs = nowMs;
}

const char* resolveSensorName(const SensorState& sensor, uint8_t channel) {
  if (sensor.name != nullptr && sensor.name[0] != '\0') {
    return sensor.name;
  }

  return Config::SHT_SENSOR_NAMES[channel];
}

float maxValidTemperature(float currentMax, const SensorState& sensor) {
  if (!sensor.valid) {
    return currentMax;
  }

  if (std::isnan(currentMax) || sensor.temperature > currentMax) {
    return sensor.temperature;
  }

  return currentMax;
}

}  // namespace

SensorManager::SensorManager()
    : m_sht(), m_oneWire(Config::PIN_ONE_WIRE), m_boxSensor(&m_oneWire) {}

void SensorManager::begin() {
  Wire.begin(Config::PIN_I2C_SDA, Config::PIN_I2C_SCL, Config::I2C_BUS_FREQUENCY_HZ);
  Wire.setClock(Config::I2C_BUS_FREQUENCY_HZ);

  debugLogf(
      DEBUG_I2C,
      "I2C",
      "Started SDA=%u SCL=%u clock=%luHz",
      Config::PIN_I2C_SDA,
      Config::PIN_I2C_SCL,
      static_cast<unsigned long>(Config::I2C_BUS_FREQUENCY_HZ));

  scanMainBus();

  m_tcaReachable = probeAddress(Config::TCA9548A_ADDRESS);
  debugLogf(
      DEBUG_I2C,
      "I2C",
      "TCA9548A address=0x%02X reachable=%s",
      Config::TCA9548A_ADDRESS,
      m_tcaReachable ? "true" : "false");

  for (uint8_t channel = 0; channel < Config::SHT_SENSOR_COUNT; ++channel) {
    if (!selectMuxChannel(channel)) {
      debugLogf(
          DEBUG_SENSORS,
          "SENSORS",
          "Boot init channel=%u name=%s select=false",
          channel,
          Config::SHT_SENSOR_NAMES[channel]);
      continue;
    }

    m_shtReady[channel] = m_sht.begin(Config::SHT31_ADDRESS);
    debugLogf(
        DEBUG_SENSORS,
        "SENSORS",
        "Boot init channel=%u name=%s begin=%s",
        channel,
        Config::SHT_SENSOR_NAMES[channel],
        m_shtReady[channel] ? "true" : "false");
  }

  selectMuxChannel(0);

  m_boxSensor.begin();
  m_boxSensor.setWaitForConversion(false);
  m_boxSensor.requestTemperatures();
  m_boxRequestIssued = true;

  debugLogf(DEBUG_SENSORS, "DS18B20", "begin GPIO=%u devices=%d", Config::PIN_ONE_WIRE, m_boxSensor.getDeviceCount());
}

void SensorManager::update(SystemState& state) {
  const uint32_t nowMs = state.nowMs;

  debugLog(DEBUG_SENSORS, "SENSORS", "Sensor polling started");

  readShtChannel(0, state.rackTop, nowMs);
  readShtChannel(1, state.rackMid, nowMs);
  readShtChannel(2, state.rackBottom, nowMs);
  readShtChannel(3, state.topSpace, nowMs);
  readShtChannel(4, state.room, nowMs);
  readBoxSensor(state, nowMs);

  state.controlTemp = NAN;
  state.controlTemp = maxValidTemperature(state.controlTemp, state.rackTop);
  state.controlTemp = maxValidTemperature(state.controlTemp, state.rackMid);
  state.controlTemp = maxValidTemperature(state.controlTemp, state.rackBottom);

  debugLogf(
      DEBUG_SENSORS,
      "SENSORS",
      "Sensor polling complete control_temp=%0.2f",
      state.controlTemp);
}

void SensorManager::scanMainBus() const {
  if (!(Config::DEBUG_ENABLED && Config::DEBUG_I2C)) {
    return;
  }

  debugLog(DEBUG_I2C, "I2C", "Main bus scan started");

  uint8_t deviceCount = 0;
  for (uint8_t address = 1; address < 127; ++address) {
    if (!probeAddress(address)) {
      continue;
    }

    deviceCount++;
    debugLogf(DEBUG_I2C, "I2C", "Found device at 0x%02X", address);
  }

  debugLogf(DEBUG_I2C, "I2C", "Main bus scan complete devices=%u", deviceCount);
}

bool SensorManager::probeAddress(uint8_t address) const {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

bool SensorManager::selectMuxChannel(uint8_t channel) const {
  if (channel >= 8) {
    return false;
  }

  Wire.beginTransmission(Config::TCA9548A_ADDRESS);
  Wire.write(1U << channel);
  return Wire.endTransmission() == 0;
}

void SensorManager::readShtChannel(uint8_t channel, SensorState& target, uint32_t nowMs) {
  const char* sensorName = resolveSensorName(target, channel);

  target.hasHumidity = true;
  target.lastUpdateMs = nowMs;

  if (!selectMuxChannel(channel)) {
    setSensorInvalid(target, nowMs, true, SensorErrorReason::TcaSelectFailed, false);
    m_shtReady[channel] = false;
    debugLogf(
        DEBUG_SENSORS,
        "SENSORS",
        "%s channel=%u select=false error=%s",
        sensorName,
        channel,
        Config::sensorErrorToString(target.errorReason));
    return;
  }

  debugLogf(DEBUG_I2C, "I2C", "TCA channel %u selected: %s", channel, sensorName);

  if (!m_shtReady[channel]) {
    m_shtReady[channel] = m_sht.begin(Config::SHT31_ADDRESS);
    debugLogf(
        DEBUG_SENSORS,
        "SENSORS",
        "%s channel=%u begin=%s",
        sensorName,
        channel,
        m_shtReady[channel] ? "true" : "false");
    if (!m_shtReady[channel]) {
      setSensorInvalid(target, nowMs, true, SensorErrorReason::Sht31BeginFailed, false);
      debugLogf(
          DEBUG_SENSORS,
          "SENSORS",
          "%s channel=%u valid=false error=%s",
          sensorName,
          channel,
          Config::sensorErrorToString(target.errorReason));
      return;
    }
  }

  const float temperature = m_sht.readTemperature();
  const float humidity = m_sht.readHumidity();
  const SensorErrorReason reason = validateEnvironmentalReading(temperature, humidity);
  const bool connected =
      reason == SensorErrorReason::Ok ||
      reason == SensorErrorReason::TempOutOfRange ||
      reason == SensorErrorReason::HumidityOutOfRange;

  target.temperature = temperature;
  target.humidity = humidity;
  target.valid = reason == SensorErrorReason::Ok;
  target.connected = connected;
  target.errorReason = reason;

  debugLogf(
      DEBUG_SENSORS,
      "SENSORS",
      "%s channel=%u temp=%0.2fC rh=%0.2f valid=%s connected=%s error=%s",
      sensorName,
      channel,
      temperature,
      humidity,
      target.valid ? "true" : "false",
      target.connected ? "true" : "false",
      Config::sensorErrorToString(target.errorReason));
}

void SensorManager::readBoxSensor(SystemState& state, uint32_t nowMs) {
  state.box.hasHumidity = false;
  state.box.humidity = NAN;
  state.box.lastUpdateMs = nowMs;

  if (!m_boxRequestIssued) {
    m_boxSensor.requestTemperatures();
    m_boxRequestIssued = true;
    setSensorInvalid(state.box, nowMs, false, SensorErrorReason::Ds18b20ReadFailed, false);
    debugLog(DEBUG_SENSORS, "DS18B20", "Temperature request re-armed");
    return;
  }

  const float temperature = m_boxSensor.getTempCByIndex(0);
  const SensorErrorReason reason = validateBoxReading(temperature);
  const bool connected =
      reason == SensorErrorReason::Ok || reason == SensorErrorReason::TempOutOfRange;

  state.box.temperature = temperature;
  state.box.valid = reason == SensorErrorReason::Ok;
  state.box.connected = connected;
  state.box.errorReason = reason;

  debugLogf(
      DEBUG_SENSORS,
      "DS18B20",
      "temp=%0.2fC valid=%s connected=%s error=%s",
      temperature,
      state.box.valid ? "true" : "false",
      state.box.connected ? "true" : "false",
      Config::sensorErrorToString(state.box.errorReason));

  m_boxSensor.requestTemperatures();
}

SensorErrorReason SensorManager::validateEnvironmentalReading(float temperature, float humidity) const {
  if (std::isnan(temperature) || std::isnan(humidity)) {
    return SensorErrorReason::ReadNan;
  }

  if (temperature < Config::SENSOR_MIN_TEMP_C || temperature > Config::SENSOR_MAX_TEMP_C) {
    return SensorErrorReason::TempOutOfRange;
  }

  if (humidity < Config::SENSOR_MIN_HUMIDITY_PERCENT || humidity > Config::SENSOR_MAX_HUMIDITY_PERCENT) {
    return SensorErrorReason::HumidityOutOfRange;
  }

  return SensorErrorReason::Ok;
}

SensorErrorReason SensorManager::validateBoxReading(float temperature) const {
  if (temperature == DEVICE_DISCONNECTED_C) {
    return SensorErrorReason::Ds18b20Disconnected;
  }

  if (std::isnan(temperature)) {
    return SensorErrorReason::Ds18b20ReadFailed;
  }

  if (temperature < Config::BOX_SENSOR_MIN_TEMP_C || temperature > Config::BOX_SENSOR_MAX_TEMP_C) {
    return SensorErrorReason::TempOutOfRange;
  }

  return SensorErrorReason::Ok;
}
