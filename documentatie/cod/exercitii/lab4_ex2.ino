// DE COMPLETAT: 2 locuri marcate cu TODO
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

  // TODO 1: daca distanta trece de 100 cm, puneti-o pe 100; altfel, cand vede tavanul, pauza tine prea mult


  // o clipire scurta, apoi o pauza care depinde de distanta
  // TODO 2: clipiti o data LED-ul LED_BUILTIN, apoi faceti o pauza cu atat mai scurta cu cat mana e mai aproape

  delay(50);
}
