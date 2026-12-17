// Exercitiul 2.1: numele vostru sus, secundele jos

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // adresa, apoi 16 litere pe 2 randuri

void setup() {
  lcd.init();
  lcd.backlight();

  // numele sta pe randul de sus si nu se mai schimba
  lcd.setCursor(0, 0);
  lcd.print("Ana si Mihai");
}

// Jos scriem din nou secundele, de doua ori pe secunda.
void loop() {
  lcd.setCursor(0, 1);
  lcd.print(millis() / 1000);
  delay(500);
}
