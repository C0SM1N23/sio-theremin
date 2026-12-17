// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 4.1: distanta pana la mana
// Senzorul HC-SR04: Trig la D4, Echo la D2, VCC la 5V, GND la GND

#include <Arduino.h>

const int PIN_TRIG = 4;
const int PIN_ECHO = 2;

float citesteDistanta() {
  // senzorul incepe masurarea dupa un impuls de 10 microsecunde
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  // Echo sta pe 1 pana se intoarce sunetul; mai mult de 25 ms nu asteptam
  long durata = pulseIn(PIN_ECHO, HIGH, 25000);
  if (durata == 0) return 100;  // niciun ecou, deci nu e nimic in apropiere
  return 50;  // TODO 1: calculati distanta in cm (58 de microsecunde pentru fiecare cm)
}

void setup() {
  pinMode(PIN_TRIG, OUTPUT);  // noi dam impulsul
  pinMode(PIN_ECHO, INPUT);   // senzorul raspunde
  Serial.begin(115200);
}

// O masurare la fiecare 200 ms.
void loop() {
  float distanta = citesteDistanta();
  // TODO 2: scrieti distanta in Serial Monitor, cu o zecimala, urmata de " cm"

  delay(200);
}
