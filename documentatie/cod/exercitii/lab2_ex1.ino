// DE COMPLETAT: 3 locuri marcate cu TODO
// Exercitiul 2.1: numele vostru sus, secundele jos

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // adresa, apoi 16 litere pe 2 randuri

void setup() {
  lcd.init();
  lcd.backlight();

  // numele sta pe randul de sus si nu se mai schimba
  lcd.setCursor(0, 0);
  // TODO 1: scrieti numele vostru

}

// Jos scriem din nou secundele, de doua ori pe secunda.
void loop() {
  // TODO 2: mutati cursorul la inceputul randului de jos

  // TODO 3: scrieti cate secunde au trecut de la pornire; millis() da milisecundele

  delay(500);
}
