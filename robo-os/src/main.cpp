#include <Arduino.h>
#include "core/RoboOS.h"

RoboOS ROBO;

void setup() {
  Serial.begin(115200);
  ROBO.begin();
}

void loop() {
  ROBO.update();
}
