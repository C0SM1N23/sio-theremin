// Exercitiul 1.4: cat de repede reactionati?

#include <Arduino.h>

const int PIN_BEC = LED_BUILTIN;  // LED-ul L de pe placa, legat la D13
const int PIN_BUTON = 7;

void setup() {
  pinMode(PIN_BEC, OUTPUT);
  pinMode(PIN_BUTON, INPUT_PULLUP);
  Serial.begin(115200);
  randomSeed(analogRead(A1));  // ca sa nu iasa aceleasi numere la fiecare pornire
}

void loop() {
  Serial.println("Pregatiti-va...");
  delay(random(2000, 6000));  // intre 2 si 6 secunde, ca sa nu puteti ghici

  // de aici porneste cronometrul
  digitalWrite(PIN_BEC, HIGH);
  unsigned long start = millis();
  while (digitalRead(PIN_BUTON) == HIGH) {}  // asteptam apasarea
  unsigned long timp = millis() - start;
  digitalWrite(PIN_BEC, LOW);

  // rezultatul, apoi o pauza pana la runda urmatoare
  Serial.print(timp);
  Serial.println(" milisecunde");
  delay(2000);
}
