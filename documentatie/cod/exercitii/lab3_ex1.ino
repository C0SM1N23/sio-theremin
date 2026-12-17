// DE COMPLETAT: 2 locuri marcate cu TODO
// Exercitiul 3.1: rotirea encoderului schimba volumul
// Encoderul: CLK la D8, DT la D9, + la 5V, GND la GND

#include <Arduino.h>

const int PIN_ENCODER_CLK = 8;  // D8 poate da intreruperi, D9 nu poate
const int PIN_ENCODER_DT = 9;

const int PASI_PE_CLIC = 2;  // CLK se schimba de doua ori la un clic
const int VOLUM_PAS = 5;

volatile int schimbariCLK = 0;  // se schimba din intrerupere
int volum = 40;                 // 0 .. 100

// DT ne spune incotro am rotit: intr-un sens e diferit de CLK, in celalalt e la fel.
void laSchimbareCLK() {
  // TODO 1: daca CLK si DT sunt diferite, schimbariCLK creste cu 1; altfel scade cu 1

}

void citesteEncoderul() {
  noInterrupts();  // altfel am putea pierde un clic venit chiar acum
  int schimbari = schimbariCLK;
  schimbariCLK = schimbari % PASI_PE_CLIC;  // jumatatea de clic ramane pentru data viitoare
  interrupts();

  // un clic intreg inseamna un pas de volum
  int clicuri = schimbari / PASI_PE_CLIC;
  if (clicuri != 0) {
    // TODO 2: schimbati volumul cu VOLUM_PAS la fiecare clic, dar tineti-l intre 0 si 100, cu constrain()

    Serial.println(volum);
  }
}

void setup() {
  Serial.begin(115200);
  // contactele encoderului duc pinii la GND, deci pornim rezistoarele interne
  pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_CLK), laSchimbareCLK, CHANGE);  // la orice schimbare a lui CLK
}

void loop() {
  citesteEncoderul();
}
