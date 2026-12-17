// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 1.1: LED-ul sta aprins cat timp tinem butonul apasat
// Butonul encoderului: SW la D7, GND la GND

#include <Arduino.h>

const int PIN_BEC = LED_BUILTIN;  // LED-ul L de pe placa, legat la D13
const int PIN_BUTON = 7;

void setup() {
  pinMode(PIN_BEC, OUTPUT);
  pinMode(PIN_BUTON, INPUT_PULLUP);  // fara PULLUP, butonul liber ar citi la intamplare
}

void loop() {
  bool apasat = false;  // TODO 1: cititi butonul cu digitalRead(); apasat inseamna LOW

  // TODO 2: daca apasat este adevarat, aprindeti LED-ul; altfel stingeti-l

}
