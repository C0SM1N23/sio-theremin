# Theremin digital cu Arduino UNO R4 WiFi

Mâna stângă controlează nota, iar mâna dreaptă controlează volumul. Cei doi senzori HC-SR04 măsoară distanțele pe rând, la intervale de 15 ms. Un al doilea timer generează sunetul la 48 kHz pe ieșirea DAC de 12 biți.

[Documentație PDF](documentatie/documentatie.pdf) · [Sursă LaTeX](documentatie/documentatie.tex) · [Programul pentru placă](src/main.cpp)

## Cum se cântă

- Apropie mâna stângă de senzor pentru a urca de la Do4 (50 cm) la Do6 (5 cm).
- Apropie mâna dreaptă pentru a crește volumul. Peste 40 cm sau în lipsa uneia dintre mâini, sunetul se oprește.
- Rotește encoderul pentru a regla volumul maxim în pași de 5%. La pornire, limita este de 40%.
- Apasă encoderul pentru a alterna între frecvență continuă (`CONT`) și note cromatice (`NOTE`).

Pe LCD apar nota și frecvența, apoi volumul curent, limita aleasă și modul. De exemplu, `Vol 24/40%  CONT` înseamnă un volum de 24% din maximul instrumentului, cu limita setată la 40%.

## Conexiuni

| Componentă | Conexiuni pe UNO R4 WiFi |
|---|---|
| HC-SR04 pentru notă | TRIG pe D4, ECHO pe D2 |
| HC-SR04 pentru volum | TRIG pe D5, ECHO pe D3 |
| Encoder KY-040 | CLK pe D8, DT pe D9, SW pe D7 |
| LCD 1602 cu adaptor PCF8574 | SDA pe A4, SCL pe A5, adresă I²C `0x27` |
| Matrice externă WS2812B 8×8 | DIN pe D6, 5 V și GND comun |
| Amplificator TDA2030A și difuzor | A0 (DAC) prin divizorul rezistiv din capitolul 4 |

La pornire, primul rând al matricei se aprinde în opt culori. Apoi, coloana indică nota, iar înălțimea barei indică volumul. Cu mâna doar deasupra senzorului de notă se aprinde un singur LED. Fără această mână, matricea se stinge.

LED-ul 0 este în colțul din stânga jos. Dacă rândurile sunt legate în sensuri alternative, setează `RANDURI_IN_ZIGZAG` la `true` în `src/main.cpp`. La schimbarea desenului, transmisia către LED-uri întrerupe sunetul aproximativ 2 ms.

## Compilare și încărcare

Din directorul proiectului, cu PlatformIO instalat, rulează pe rând comenzile de compilare, încărcare și monitorizare.

```sh
pio run
pio run -t upload
pio device monitor -b 115200
```

PlatformIO instalează bibliotecile din [platformio.ini](platformio.ini). Monitorul serial arată distanțele în centimetri, coloana LED numerotată de la 0, înălțimea barei și starea ultimei scrieri pe LCD. `I2C 0` indică un transfer confirmat de adaptor.

## Documentație

Cele nouă laboratoare includ [exerciții](documentatie/cod/exercitii) și [rezolvări](documentatie/cod/rezolvari) pentru Arduino IDE. Aceste fișiere sunt folosite la compilarea documentației. PlatformIO compilează doar `src/main.cpp`.

Pentru a regenera PDF-ul cu XeLaTeX și latexmk, rulează din rădăcina proiectului următoarele comenzi.

```sh
cd documentatie
latexmk -xelatex documentatie.tex
```
