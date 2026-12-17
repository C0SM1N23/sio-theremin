// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 7.1: o sirena, cu biblioteca

#include <Arduino.h>
#include "analogWave.h"

analogWave sunet(DAC);  // DAC este pinul A0

void setup() {
  sunet.sine(440);       // nota La
  sunet.amplitude(0.4);  // 40% din volumul maxim
}

// Frecventa urca de la 400 la 900 Hz si coboara inapoi, in pasi de 5 Hz.
void loop() {
  // in sus
  for (int f = 400; f < 900; f += 5) {
    // TODO 1: dati sunetului frecventa f, cu sunet.freq(), si asteptati 5 ms

  }

  // in jos
  // TODO 2: acum de la 900 inapoi la 400

}
