// Exercitiul 5.2: cu cat mana e mai aproape de senzor, cu atat bara de pe matrice e mai inalta
// Senzorul: Trig la D4, Echo la D2. Matricea: DIN la D6

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

const int PIN_TRIG = 4;
const int PIN_ECHO = 2;
const int PIN_MATRICE = 6;

Adafruit_NeoPixel matrice(64, PIN_MATRICE, NEO_GRB + NEO_KHZ800);  // ca in exemplu

// ca la exercitiul 4.1
float citesteDistanta() {
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long durata = pulseIn(PIN_ECHO, HIGH, 25000);
  if (durata == 0) return 100;  // niciun ecou, deci nu e nimic in apropiere
  return durata / 58.0;
}

// ca la exercitiul 5.1
int pozitie(int coloana, int rand) {
  return rand * 8 + coloana;
}

void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  matrice.begin();
  matrice.setBrightness(20);  // ca in exemplu
}

void loop() {
  float d = constrain(citesteDistanta(), 5, 50);
  int inaltime = lroundf((50 - d) / 45 * 8);  // 0 randuri la 50 cm, 8 la 5 cm

  // randurile de jos, pana la inaltime, se aprind pe toata latimea
  matrice.clear();
  for (int rand = 0; rand < inaltime; rand++) {
    uint32_t culoare = matrice.ColorHSV(21845 - rand * 3120);  // de jos in sus, din verde in rosu
    for (int coloana = 0; coloana < 8; coloana++) {
      matrice.setPixelColor(pozitie(coloana, rand), culoare);
    }
  }
  matrice.show();
  delay(50);  // cam 20 de desene pe secunda
}
