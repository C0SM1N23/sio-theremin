// Exercitiul 5.3: inima bate mai repede cand mana se apropie

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

const int PIN_TRIG = 4;
const int PIN_ECHO = 2;
const int PIN_MATRICE = 6;

Adafruit_NeoPixel matrice(64, PIN_MATRICE, NEO_GRB + NEO_KHZ800);  // ca in exemplu

// inima mare si inima mica: cand le schimbam, pare ca bate
const byte INIMA[8] = {
  0b01100110,
  0b11111111,
  0b11111111,
  0b11111111,
  0b01111110,
  0b00111100,
  0b00011000,
  0b00000000,
};

const byte INIMA_MICA[8] = {
  0b00000000,
  0b00000000,
  0b00100100,
  0b01111110,
  0b00111100,
  0b00011000,
  0b00000000,
  0b00000000,
};

// ca la 4.1
float citesteDistanta() {
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long durata = pulseIn(PIN_ECHO, HIGH, 25000);
  if (durata == 0) return 100;
  return durata / 58.0;
}

// ca la 5.1
int pozitie(int coloana, int rand) {
  return rand * 8 + coloana;
}

// Trece prin toti bitii desenului si aprinde LED-urile unde bitul e 1.
void deseneaza(const byte desen[8], uint32_t culoare) {
  matrice.clear();
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) {
      if (desen[r] & (0x80 >> c)) matrice.setPixelColor(pozitie(c, 7 - r), culoare);
    }
  }
  matrice.show();
}

void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  matrice.begin();
  matrice.setBrightness(20);  // ca in exemplu
}

void loop() {
  float d = constrain(citesteDistanta(), 5, 100);
  int pauza = d * 10;  // la 5 cm, 50 ms; la un metru, o secunda

  // o bataie: inima mare putin, apoi cea mica pana la bataia urmatoare
  deseneaza(INIMA, matrice.Color(255, 0, 0));
  delay(150);
  deseneaza(INIMA_MICA, matrice.Color(255, 0, 0));
  delay(pauza);
}
