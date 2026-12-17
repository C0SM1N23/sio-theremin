// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 5.1: o inima pe matrice

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

const int PIN_MATRICE = 6;

Adafruit_NeoPixel matrice(64, PIN_MATRICE, NEO_GRB + NEO_KHZ800);  // ca in exemplu

// Fiecare octet e un rand, de sus in jos. Bitul din stanga e coloana din stanga.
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

// LED-ul 0 e jos, in stanga, iar LED-urile merg rand dupa rand.
int pozitie(int coloana, int rand) {
  return 0;  // TODO 1: numarul LED-ului din coloana si randul date
}

// Trece prin toti bitii desenului si aprinde LED-urile unde bitul e 1.
void deseneaza(const byte desen[8], uint32_t culoare) {
  matrice.clear();
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) {
      // TODO 2: daca in desen[r] bitul coloanei c e 1, aprindeti LED-ul; randul de sus are numarul 7

    }
  }
  matrice.show();
}

void setup() {
  matrice.begin();
  matrice.setBrightness(20);  // ca in exemplu
  deseneaza(INIMA, matrice.Color(255, 0, 0));
}

void loop() {}
