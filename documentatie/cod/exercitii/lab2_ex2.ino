// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 2.2: adaugam butonul; jos apare de cate ori a fost apasat
// Butonul encoderului: SW la D7

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);
const int PIN_BUTON = 7;

int apasari = 0;
bool apasatInainte = false;  // ca la 1.2

void setup() {
  pinMode(PIN_BUTON, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Ana si Mihai");
}

void loop() {
  bool apasat = (digitalRead(PIN_BUTON) == LOW);

  // doar in clipa apasarii scriem numarul nou; LCD-ul nu trebuie rescris tot timpul
  if (apasat && !apasatInainte) {
    // TODO 1: numarati apasarea

    // TODO 2: scrieti pe randul de jos "Apasari: " si numarul lor

  }

  apasatInainte = apasat;  // ca la 1.2
  delay(20);
}
