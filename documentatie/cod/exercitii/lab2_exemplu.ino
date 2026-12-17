// Exemplu: primul text pe LCD
// LCD-ul: SDA la A4, SCL la A5

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);  // adresa, apoi 16 litere pe 2 randuri

void setup() {
  lcd.init();
  lcd.backlight();  // fara lumina abia se vede textul

  lcd.setCursor(0, 0);  // coloana si randul, numarate de la 0
  lcd.print("Salut!");
}

void loop() {}
