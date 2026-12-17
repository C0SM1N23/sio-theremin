// Exemplu: primul sunet, nota La
// A0 -> rezistoare -> amplificator -> difuzor

#include <Arduino.h>
#include "analogWave.h"

analogWave sunet(DAC);  // DAC este pinul A0

void setup() {
  sunet.sine(440);       // nota La
  sunet.amplitude(0.4);  // 40% din volumul maxim
}

void loop() {}
