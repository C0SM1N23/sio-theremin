// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 4.3: adaugam LCD-ul; sus apare distanta, jos o bara
// LCD-ul: SDA la A4, SCL la A5

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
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
  lcd.init();
  lcd.backlight();
}

void loop() {
  float distanta = citesteDistanta();

  // sus: distanta, cu o zecimala
  lcd.setCursor(0, 0);
  lcd.print(distanta, 1);
  lcd.print(" cm      ");  // spatiile sterg ce a ramas de la un numar mai lung

  int patratele = 0;  // TODO 1: un patratel pentru fiecare 3 cm
  // jos: bara, scrisa toata, ca sa stearga si patratelele vechi
  lcd.setCursor(0, 1);
  for (int i = 0; i < 16; i++) {
    // TODO 2: primele patratele locuri sunt pline, lcd.write((uint8_t)0xFF); restul goale, lcd.write(' ')

  }
  delay(100);
}
