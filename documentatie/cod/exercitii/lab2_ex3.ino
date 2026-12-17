// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 2.3: LCD fara LiquidCrystal_I2C. Trimitem noi octetii, prin I2C.

#include <Arduino.h>
#include <Wire.h>

const int ADRESA_LCD = 0x27;  // aceeasi ca in exemplu

// Fiecare bit trimis misca un pin al LCD-ului: 7..4 datele, 3 lumina, 2 EN, 1 RW, 0 RS
const uint8_t LCD_LUMINA = 0x08;
const uint8_t LCD_EN = 0x04;
const uint8_t LCD_COMANDA = 0x00;
const uint8_t LCD_LITERA = 0x01;

// LCD-ul primeste cate 4 biti odata si ii citeste cand EN trece din 1 in 0.
void lcdTrimite4Biti(uint8_t biti, uint8_t tip) {
  uint8_t pini = (biti & 0xF0) | tip | LCD_LUMINA;  // datele sus, jos lumina si tipul
  Wire.write(pini);
  Wire.write(pini | LCD_EN);
  Wire.write(pini);
}

// Modulul are doar 4 fire de date, asa ca litera pleaca in doua bucati.
void lcdTrimite(uint8_t valoare, uint8_t tip) {
  lcdTrimite4Biti(valoare, tip);
  // TODO 1: trimiteti si jumatatea din dreapta (mutati-o cu 4 pozitii la stanga, cu <<)

}

// LCD-ul porneste cu 8 fire de date. Pasii astia, din foaia lui de catalog, il trec pe 4.
void lcdPregateste() {
  const uint8_t pasi[4] = {0x30, 0x30, 0x30, 0x20};
  for (int i = 0; i < 4; i++) {
    // fiecare pas pleaca separat, iar dupa el LCD-ul are nevoie de cateva milisecunde
    Wire.beginTransmission(ADRESA_LCD);
    lcdTrimite4Biti(pasi[i], LCD_COMANDA);
    Wire.endTransmission();
    delay(5);
  }

  // de aici LCD-ul primeste cate 8 biti, in doua jumatati
  Wire.beginTransmission(ADRESA_LCD);
  lcdTrimite(0x28, LCD_COMANDA);  // doua randuri
  lcdTrimite(0x0C, LCD_COMANDA);  // ecran pornit, fara cursor
  lcdTrimite(0x06, LCD_COMANDA);  // scrie de la stanga la dreapta
  lcdTrimite(0x02, LCD_COMANDA);  // inapoi la inceput
  Wire.endTransmission();
  delay(2);
}

// text are mereu 16 caractere, ca sa acopere tot ce era pe rand
void lcdScrieRand(int rand, const char *text) {
  Wire.beginTransmission(ADRESA_LCD);
  lcdTrimite(rand == 0 ? 0x80 : 0xC0, LCD_COMANDA);  // muta cursorul la inceputul randului
  // TODO 2: trimiteti pe rand cele 16 litere din text, cu lcdTrimite(); tipul este LCD_LITERA

  Wire.endTransmission();  // abia acum pleaca tot randul, intr-o singura transmisie
}

void setup() {
  Wire.begin();
  delay(50);  // LCD-ul porneste mai greu decat placa
  lcdPregateste();
  lcdScrieRand(0, "   Buna ziua!   ");
  lcdScrieRand(1, "  trimis de noi ");
}

void loop() {}
