// Exercitiul 4.2: adaugam LED-ul de pe placa; clipeste mai des cand mana e mai aproape

#include <Arduino.h>

const int PIN_TRIG = 4;
const int PIN_ECHO = 2;

// ca la 4.1: impuls pe Trig, apoi cat timp sta Echo pe 1
float citesteDistanta() {
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long durata = pulseIn(PIN_ECHO, HIGH, 25000);
  if (durata == 0) return 100;  // niciun ecou, deci nu e nimic in apropiere
  return durata / 58.0;
}

void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(LED_BUILTIN, OUTPUT);  // LED-ul L, de pe placa
  Serial.begin(115200);
}

void loop() {
  // distanta, ca la 4.1
  float distanta = citesteDistanta();
  Serial.print(distanta, 1);
  Serial.println(" cm");

  if (distanta > 100) distanta = 100;  // altfel, cand senzorul vede tavanul, pauza ar tine doua secunde

  // o clipire scurta, apoi o pauza care depinde de distanta
  digitalWrite(LED_BUILTIN, HIGH);
  delay(50);
  digitalWrite(LED_BUILTIN, LOW);
  delay(distanta * 10);  // la 50 cm jumatate de secunda, la 5 cm aproape deloc
}
