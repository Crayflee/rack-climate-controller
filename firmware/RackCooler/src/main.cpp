#include <Arduino.h>

#include "system_manager.h"

namespace {

SystemManager g_systemManager;

}  // namespace

void setup() {
  g_systemManager.begin();
}

void loop() {
  g_systemManager.update();
}
