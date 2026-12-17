// Exemplu: LED-urile matricei se aprind pe rand, in ordinea in care sunt legate
// Matricea: DIN la D6, 5V la linia rosie, GND la linia albastra

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

const int PIN_MATRICE = 6;

// 64 de LED-uri pe pinul D6; fiecare primeste culoarea ca verde, rosu, albastru, la 800 kHz
Adafruit_NeoPixel matrice(64, PIN_MATRICE, NEO_GRB + NEO_KHZ800);

void setup() {
  matrice.begin();
  matrice.setBrightness(20);  // din 255; e destul de luminos si nu trage mult curent din USB
}

void loop() {
  // un singur LED aprins odata, pe rand, de la 0 la 63
  for (int i = 0; i < 64; i++) {
    matrice.clear();
    matrice.setPixelColor(i, matrice.Color(0, 0, 255));  // rosu, verde, albastru: aici doar albastru
    matrice.show();  // abia acum pleaca culorile spre matrice
    delay(150);
  }
}
