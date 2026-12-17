// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 3.3: ca la 3.2, dar CLK si DT sunt cititi dintr-un registru
// D8 este P304 si D9 este P303: bitii 4 si 3 din portul 3

#include <Arduino.h>

const int PIN_ENCODER_CLK = 8;  // D8 poate da intreruperi, D9 nu poate
const int PIN_ENCODER_DT = 9;
const int PIN_ENCODER_BUTON = 7;

const int PASI_PE_CLIC = 2;  // CLK se schimba de doua ori la un clic
const int VOLUM_PAS = 5;
const unsigned long PAUZA_BUTON_MS = 50;

volatile int schimbariCLK = 0;  // se schimba din intrerupere
int volum = 40;                 // 0 .. 100
bool modNote = false;

// pentru buton, ca la exercitiul 1.2, plus momentul ultimei schimbari
bool butonApasatInainte = false;
unsigned long ultimaSchimbareButon = 0;

// DT ne spune incotro am rotit: intr-un sens e diferit de CLK, in celalalt e la fel.
void laSchimbareCLK() {
  uint16_t pini = R_PORT3->PIDR;  // CLK si DT din aceeasi clipa
  bool clk = false;  // TODO 1: luati bitul 4 din pini
  bool dt = false;   // TODO 2: luati bitul 3 din pini

  if (clk != dt) schimbariCLK++;
  else schimbariCLK--;
}

// De exemplu "Volum 40%  CONT".
void scrieStarea() {
  Serial.print("Volum ");
  Serial.print(volum);
  Serial.println(modNote ? "%  NOTE" : "%  CONT");
}

void citesteEncoderul() {
  noInterrupts();  // altfel am putea pierde un clic venit chiar acum
  int schimbari = schimbariCLK;
  schimbariCLK = schimbari % PASI_PE_CLIC;  // jumatatea de clic ramane pentru data viitoare
  interrupts();

  // un clic intreg inseamna un pas de volum
  int clicuri = schimbari / PASI_PE_CLIC;
  if (clicuri != 0) {
    volum = constrain(volum + clicuri * VOLUM_PAS, 0, 100);
    scrieStarea();
  }
}

void citesteButonul() {
  bool apasat = (digitalRead(PIN_ENCODER_BUTON) == LOW);

  // contactul tremura putin si o apasare ar parea mai multe
  if (apasat != butonApasatInainte && millis() - ultimaSchimbareButon > PAUZA_BUTON_MS) {
    // a trecut destul timp de la ultima schimbare, deci e o apasare sau o eliberare adevarata
    ultimaSchimbareButon = millis();
    butonApasatInainte = apasat;
    if (apasat) {
      modNote = !modNote;
      scrieStarea();
    }
  }
}

void setup() {
  Serial.begin(115200);
  // contactele encoderului duc pinii la GND, deci pornim rezistoarele interne
  pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DT, INPUT_PULLUP);
  pinMode(PIN_ENCODER_BUTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_CLK), laSchimbareCLK, CHANGE);  // la orice schimbare a lui CLK
}

void loop() {
  citesteEncoderul();
  citesteButonul();
}
