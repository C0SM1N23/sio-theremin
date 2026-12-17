// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 1.2: adaugam numaratoarea apasarilor, scrisa in Serial Monitor

#include <Arduino.h>

const int PIN_BEC = LED_BUILTIN;  // LED-ul L de pe placa, legat la D13
const int PIN_BUTON = 7;

int apasari = 0;
bool apasatInainte = false;  // cum era butonul data trecuta prin loop()

void setup() {
  pinMode(PIN_BEC, OUTPUT);
  pinMode(PIN_BUTON, INPUT_PULLUP);  // ca la 1.1
  Serial.begin(115200);              // aceeasi viteza se alege si in Serial Monitor
}

void loop() {
  // LED-ul urmareste butonul, ca la 1.1
  bool apasat = (digitalRead(PIN_BUTON) == LOW);

  if (apasat) digitalWrite(PIN_BEC, HIGH);
  else digitalWrite(PIN_BEC, LOW);

  // numaram doar clipa apasarii, altfel contorul ar creste cat tinem butonul apasat
  if (apasat && !apasatInainte) {
    // TODO 1: cresteti apasari cu 1

    // TODO 2: scrieti apasari in Serial Monitor, cu Serial.println()

  }

  apasatInainte = apasat;
  delay(20);  // mai des nu e nevoie sa citim butonul
}
