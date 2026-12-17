// Exercitiul 1.3: butonul si LED-ul de la 1.1, dar prin registri
// LED-ul L (D13) este pinul P102, butonul (D7) este P112: bitii 2 si 12 din portul 1

#include <Arduino.h>

const int BIT_BEC = 2;
const int BIT_BUTON = 12;

void setup() {
  pinMode(7, INPUT_PULLUP);      // rezistorul intern e mai simplu de pornit de aici
  R_PORT1->PDR |= 1 << BIT_BEC;  // LED-ul are nevoie de o iesire
}

void loop() {
  // apasat, butonul leaga pinul la GND
  bool apasat = (R_PORT1->PIDR & (1 << BIT_BUTON)) == 0;

  if (apasat) R_PORT1->POSR = 1 << BIT_BEC;  // aprins
  else R_PORT1->PORR = 1 << BIT_BEC;         // stins
}
