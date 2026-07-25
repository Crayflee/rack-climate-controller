#pragma once

#include <Adafruit_SHT31.h>
#include <DallasTemperature.h>
#include <OneWire.h>

#include "state.h"

class SensorManager {
 public:
  SensorManager();

 void begin();
  void update(SystemState& state);

 private:
  void scanMainBus() const;
  bool probeAddress(uint8_t address) const;
  bool selectMuxChannel(uint8_t channel) const;
  void readShtChannel(uint8_t channel, SensorState& target, uint32_t nowMs);
  void readBoxSensor(SystemState& state, uint32_t nowMs);
  SensorErrorReason validateEnvironmentalReading(float temperature, float humidity) const;
  SensorErrorReason validateBoxReading(float temperature) const;

  Adafruit_SHT31 m_sht;
  OneWire m_oneWire;
  DallasTemperature m_boxSensor;
  bool m_shtReady[5] = {};
  bool m_boxRequestIssued = false;
  bool m_tcaReachable = false;
};
