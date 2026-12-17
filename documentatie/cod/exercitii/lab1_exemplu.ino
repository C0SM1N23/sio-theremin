// Exemplu: LED care clipeste

#include <Arduino.h>

const int PIN_BEC = LED_BUILTIN;  // LED-ul L de pe placa, legat la D13

// setup() ruleaza o data, la pornire
void setup() {
  pinMode(PIN_BEC, OUTPUT);
}

// apoi loop() se repeta cat timp placa are curent
void loop() {
  digitalWrite(PIN_BEC, HIGH);
  delay(500);                   // milisecunde
  digitalWrite(PIN_BEC, LOW);
  delay(500);
}
