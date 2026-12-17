// DE COMPLETAT: 3 locuri marcate cu TODO
// Exercitiul 1.3: butonul si LED-ul de la 1.1, dar prin registri
// LED-ul L (D13) este pinul P102, butonul (D7) este P112: bitii 2 si 12 din portul 1

#include <Arduino.h>

const int BIT_BEC = 2;
const int BIT_BUTON = 12;

void setup() {
  pinMode(7, INPUT_PULLUP);      // rezistorul intern e mai simplu de pornit de aici
  // TODO 1: faceti din pinul LED-ului o iesire (in PDR, bitul BIT_BEC pe 1)

}

void loop() {
  // apasat, butonul leaga pinul la GND
  bool apasat = false;  // TODO 2: cititi din PIDR bitul BIT_BUTON

  // TODO 3: daca apasat este adevarat, puneti pinul LED-ului pe 1 (cu POSR); altfel pe 0 (cu PORR)

}
