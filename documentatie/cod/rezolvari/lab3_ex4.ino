// Exercitiul 3.4: seiful. Se deschide cand apasati, pe rand, la cele trei numere din cod

#include <Arduino.h>

const int PIN_ENCODER_CLK = 8;  // D8 poate da intreruperi, D9 nu poate
const int PIN_ENCODER_DT = 9;
const int PIN_ENCODER_BUTON = 7;

const int PASI_PE_CLIC = 2;  // CLK se schimba de doua ori la un clic
const int VOLUM_PAS = 5;
const unsigned long PAUZA_BUTON_MS = 50;

volatile int schimbariCLK = 0;  // se schimba din intrerupere
int volum = 40;                 // 0 .. 100

// pentru buton, ca la exercitiul 1.2, plus momentul ultimei schimbari
bool butonApasatInainte = false;
unsigned long ultimaSchimbareButon = 0;

// DT ne spune incotro am rotit: intr-un sens e diferit de CLK, in celalalt e la fel.
void laSchimbareCLK() {
  if (digitalRead(PIN_ENCODER_CLK) != digitalRead(PIN_ENCODER_DT)) schimbariCLK++;
  else schimbariCLK--;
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
    Serial.println(volum);
  }
}

// Cifrul seifului. Fiecare apasare verifica urmatorul numar din el.
const int COD[3] = {35, 70, 15};
int nimerite = 0;  // cate numere din cod au fost nimerite pana acum

void incearcaSeiful() {
  if (volum == COD[nimerite]) nimerite++;
  else nimerite = 0;  // un numar gresit si o luati de la capat

  // toate trei nimerite, in ordine
  if (nimerite == 3) {
    Serial.println("*** Seiful s-a deschis! ***");
    nimerite = 0;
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
      incearcaSeiful();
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
