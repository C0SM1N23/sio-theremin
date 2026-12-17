// Exercitiul 2.4: numele se plimba pe ecran

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const char NUME[] = "Ana";
const int ULTIMA_POZITIE = 16 - strlen(NUME);  // mai la dreapta nu mai incape

int pozitie = 0;
int directie = 1;  // 1 = spre dreapta, -1 = spre stanga

void setup() {
  lcd.init();
  lcd.backlight();
}

// Stergem tot si scriem numele cu o coloana mai incolo.
void loop() {
  lcd.clear();
  lcd.setCursor(pozitie, 0);
  lcd.print(NUME);
  delay(300);

  pozitie += directie;
  if (pozitie == 0 || pozitie == ULTIMA_POZITIE) directie = -directie;  // la margine se intoarce
}
