// Theremin cu doi senzori HC-SR04 - Arduino UNO R4
// Mana stanga deasupra senzorului de nota da nota, mana dreapta deasupra senzorului de volum da volumul
// (aproape = tare, fara mana = liniste). Encoderul da volumul maxim, butonul lui schimba modul CONT / NOTE.

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>
#include <FspTimer.h>
#include <IRQManager.h>
#include <math.h>

// Senzorii sunt pe portul 1 al microcontrolerului. Pinii ECHO sunt intrarile timerului GPT1:
//   nota:  TRIG D4 = P106, ECHO D2 = P104 = GTIOC1B -> captura in GTCCRB
//   volum: TRIG D5 = P107, ECHO D3 = P105 = GTIOC1A -> captura in GTCCRA
const int BIT_TRIG_NOTA = 6;
const int BIT_ECHO_NOTA = 4;
const int BIT_TRIG_VOLUM = 7;
const int BIT_ECHO_VOLUM = 5;
const int PSEL_GPT1 = 3;  // in PmnPFS, functia 3 leaga pinul de GPT1
const int PIN_ENCODER_CLK = 8;  // pe R4, D9 nu are intrerupere, D8 are
const int PIN_ENCODER_DT = 9;
const int PIN_ENCODER_BUTON = 7;

const int ADRESA_LCD = 0x27;
const int PIN_MATRICE = 6;  // DIN
const int LATURA = 8;
const bool RANDURI_IN_ZIGZAG = false;
const unsigned long PERIOADA_MATRICE_MS = 200;

const float DISTANTA_MIN_CM = 5.0;
const float DISTANTA_MAX_CM = 50.0;
const float FRECVENTA_MIN_HZ = 261.63;  // Do4
const float NUMAR_OCTAVE = 2.0;
const double FRECVENTA_LA4 = 440.0;
const int NUMAR_MIDI_LA4 = 69;

// Volumul din mana dreapta merge in decibeli, pentru ca urechea aude logaritmic:
// la 5 cm e 0 dB (tot volumul maxim), la 40 cm e -30 dB, mai sus e liniste.
// Asa fiecare centimetru schimba volumul cu cat se aude la fel (~0,86 dB).
const float VOLUM_DISTANTA_MAX_CM = 40.0;
const float VOLUM_DB_LA_MAX = -30.0;

const int VOLUM_LA_PORNIRE = 40;
const int VOLUM_PAS = 5;
const int PASI_PE_CLIC = 2;
const unsigned long PAUZA_BUTON_MS = 50;

const double ECOU_US_PE_CM = 58.0;  // sunetul face dus-intors 2 cm in 58 us
// GPT1 numara cu PCLKD = 48 MHz, fara prescaler: 48 de tacti intr-o microsecunda
const double TACTI_PE_US = 48.0;
const double TACTI_PE_CM = TACTI_PE_US * ECOU_US_PE_CM;
const int PRIORITATE_ECOU = 3;  // mai mica decat a sunetului (2), ca sunetul sa nu fie intrerupt
const float NICIO_DISTANTA = -1;
// GPT1 trece prin 0 la fiecare 15 ms si da o intrerupere; atunci primeste TRIG un senzor.
// Senzorii merg pe rand, deci fiecare e masurat la 30 ms.
const double PERIOADA_MASURARE_MS = 15.0;
const uint32_t TACTI_PERIOADA = TACTI_PE_US * 1000 * PERIOADA_MASURARE_MS;  // 720 000
const uint32_t TACTI_TRIG = TACTI_PE_US * 10;                              // 10 us
const int PRIORITATE_MASURARE = 4;  // sub sunet (2) si sub ecouri (3)
// cate masurari la rand fara mana (cate 30 ms) pana zicem ca mana a plecat;
// mana dreapta e in miscare si pierde mai des ecoul, deci are voie la mai multe ratari
const int RATARI_NOTA = 6;
const int RATARI_VOLUM = 12;
const float SALT_MAXIM_CM = 8.0;
const float NETEZIRE_MIN = 0.1;
const float NETEZIRE_CRESTERE = 0.1;
const float PRAG_SCHIMBARE_NOTA = 0.7;

const unsigned long PERIOADA_AFISARE_MS = 400;

const float ESANTIOANE_PE_SECUNDA = 48000.0;
const double FAZA_O_PERIOADA = 4294967296.0;
const float PAS_PENTRU_1HZ = FAZA_O_PERIOADA / ESANTIOANE_PE_SECUNDA;
const int ALUNECARE_CONT = 10;
const int ALUNECARE_NOTE = 7;
const int PRIORITATE_SUNET = 2;
const int MIJLOC_DAC = 2048;
const int VALOARE_MAXIMA_DAC = 4095;
const int ESANTIOANE_PORNIRE = 16384;

const char *NUME_NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

volatile int pasDorit = 0;
volatile int amplitudineDorita = 0;  // 0 .. 1024
volatile int alunecare = ALUNECARE_CONT;

uint32_t faza = 0;
int pasAcum = 0;
int amplitudineAcum = 0;  // 0 .. 1024
int esantioaneDeLaPornire = 0;

int sinus[256];
FspTimer timerSunet;

struct Senzor {
  int bitTrig;
  int bitEcho;
  int ratariPanaLaLiniste;
  volatile bool ecouInceput;     // a venit frontul crescator
  volatile uint32_t inceputEcou;  // contorul GPT1 la frontul crescator
  volatile uint32_t turaInceput;  // in a cata perioada de 15 ms a venit frontul crescator
  volatile uint32_t durataEcou;   // in tacti de 48 MHz
  volatile bool ecouNou;          // durataEcou e o masurare inca necitita
  volatile bool mana;
  int ratari;
  float citireVeche;
  float citireAnterioara;
  volatile float distantaNetezita;
};

Senzor senzorNota = {BIT_TRIG_NOTA, BIT_ECHO_NOTA, RATARI_NOTA, false, 0, 0, 0, false,
                     false, 0, NICIO_DISTANTA, NICIO_DISTANTA, NICIO_DISTANTA};
Senzor senzorVolum = {BIT_TRIG_VOLUM, BIT_ECHO_VOLUM, RATARI_VOLUM, false, 0, 0, 0, false,
                      false, 0, NICIO_DISTANTA, NICIO_DISTANTA, NICIO_DISTANTA};
bool ultimulTrigLaVolum = true;
IRQn_Type intrerupereEcouNota;
IRQn_Type intrerupereEcouVolum;
IRQn_Type intrerupereMasurare;
volatile uint32_t ture = 0;  // cate perioade de 15 ms au trecut

volatile float frecventa = FRECVENTA_MIN_HZ;
int notaCurenta = 0;
volatile bool modNote = false;
volatile int volumMaxim = VOLUM_LA_PORNIRE;  // din encoder, 0 .. 100
volatile float fractieVolum = 0;             // din senzorul de volum, 0 .. 1 din volumul maxim

volatile int schimbariCLK = 0;
bool butonApasatInainte = false;
unsigned long ultimaSchimbareButon = 0;

unsigned long ultimaAfisare = 0;

LiquidCrystal_I2C lcd(ADRESA_LCD, 16, 2);
Adafruit_NeoPixel matrice(LATURA * LATURA, PIN_MATRICE, NEO_GRB + NEO_KHZ800);
unsigned long ultimaMatrice = 0;
int coloanaAfisata = -1;
int inaltimeAfisata = -1;

void esantionNou(timer_callback_args_t *) {
  // mijlocul semnalului urca incet la pornire, ca difuzorul sa nu pocneasca
  if (esantioaneDeLaPornire < ESANTIOANE_PORNIRE) esantioaneDeLaPornire++;
  int mijloc = MIJLOC_DAC * esantioaneDeLaPornire / ESANTIOANE_PORNIRE;

  int tinta = amplitudineDorita;
  if (amplitudineAcum < tinta) amplitudineAcum++;
  else if (amplitudineAcum > tinta) amplitudineAcum--;

  if (amplitudineAcum == 0) {
    pasAcum = pasDorit;
  } else {
    pasAcum += (pasDorit - pasAcum) >> alunecare;  // >> 10 inseamna / 1024
  }

  faza += pasAcum;

  // primii 8 biti ai fazei aleg punctul din tabel, urmatorii 8 spun cat de aproape e punctul urmator
  int punct = faza >> 24;
  int fractiune = (faza >> 16) & 0xFF;
  int a = sinus[punct];
  int b = sinus[(punct + 1) & 0xFF];
  int valoareSinus = a + (((b - a) * fractiune) >> 8);

  int valoare = mijloc + ((valoareSinus * amplitudineAcum) >> 10);
  if (valoare < 0) valoare = 0;
  if (valoare > VALOARE_MAXIMA_DAC) valoare = VALOARE_MAXIMA_DAC;
  R_DAC->DADR[0] = valoare;  // analogWrite() e prea lent aici
}

bool pornesteSunetul() {
  uint8_t tipTimer;
  int8_t canal = FspTimer::get_available_timer(tipTimer);
  if (canal < 0) {
    FspTimer::force_use_of_pwm_reserved_timer();
    canal = FspTimer::get_available_timer(tipTimer, true);
  }
  if (canal < 0) return false;

  timerSunet.begin(TIMER_MODE_PERIODIC, tipTimer, canal, ESANTIOANE_PE_SECUNDA, 0.0f, esantionNou);
  timerSunet.setup_overflow_irq(PRIORITATE_SUNET);
  timerSunet.open();
  timerSunet.start();
  return true;
}

// La fiecare front pe ECHO, GPT1 copiaza singur contorul in GTCCRA / GTCCRB (input capture),
// deci momentul e exact chiar daca intreruperea vine putin mai tarziu.
void ecouPrins(Senzor &s, uint32_t moment) {
  if (R_PORT1->PIDR & (1 << s.bitEcho)) {
    s.inceputEcou = moment;  // ECHO e 1: a fost frontul crescator
    s.turaInceput = ture;
    s.ecouInceput = true;
  } else if (s.ecouInceput) {
    s.ecouInceput = false;
    // o mana (sub 50 cm) da un ecou de sub 3 ms, care se termina in aceeasi perioada de 15 ms;
    // un ecou care trece in perioada urmatoare e de la ceva departe (tavanul), nu e mana
    if (ture == s.turaInceput && moment > s.inceputEcou) {
      s.durataEcou = moment - s.inceputEcou;
      s.ecouNou = true;
    }
  }
}

void laEcouNota() {
  R_ICU->IELSR[intrerupereEcouNota] &= ~R_ICU_IELSR_IR_Msk;  // sterge cererea de intrerupere
  ecouPrins(senzorNota, R_GPT1->GTCCR[1]);                     // GTCCRB
}

void laEcouVolum() {
  R_ICU->IELSR[intrerupereEcouVolum] &= ~R_ICU_IELSR_IR_Msk;
  ecouPrins(senzorVolum, R_GPT1->GTCCR[0]);                    // GTCCRA
}

void pinPeGpt1(int bit) {
  R_PFS->PORT[1].PIN[bit].PmnPFS = 0;  // intai intrare obisnuita
  R_PFS->PORT[1].PIN[bit].PmnPFS = (PSEL_GPT1 << R_PFS_PORT_PIN_PmnPFS_PSEL_Pos) | (1 << R_PFS_PORT_PIN_PmnPFS_PMR_Pos);
}

void laPasMasurare();

bool pornesteTimerulSenzorilor() {
  // TRIG: P106 si P107 iesiri, pe 0
  R_PORT1->PORR = (1 << BIT_TRIG_NOTA) | (1 << BIT_TRIG_VOLUM);
  R_PORT1->PDR |= (1 << BIT_TRIG_NOTA) | (1 << BIT_TRIG_VOLUM);

  // ECHO: P104 si P105 trec la functia GPT1. PmnPFS se poate scrie doar cu PWPR deblocat.
  R_PMISC->PWPR = 0;
  R_PMISC->PWPR = 1 << R_PMISC_PWPR_PFSWE_Pos;
  pinPeGpt1(BIT_ECHO_NOTA);
  pinPeGpt1(BIT_ECHO_VOLUM);
  R_PMISC->PWPR = 0;
  R_PMISC->PWPR = 1 << R_PMISC_PWPR_B0WI_Pos;

  R_MSTP->MSTPCRD &= ~(1 << R_MSTP_MSTPCRD_MSTPD5_Pos);  // porneste modulul GPT320-321

  R_GPT1->GTCR = 0;             // oprit; mod dinte de fierastrau; PCLKD / 1
  R_GPT1->GTUDDTYC = 1;         // numara in sus
  R_GPT1->GTPR = TACTI_PERIOADA - 1;  // numara 0 .. 719 999, deci trece prin 0 la fiecare 15 ms
  R_GPT1->GTCNT = 0;
  R_GPT1->GTIOR = (1 << R_GPT0_GTIOR_NFAEN_Pos) | (1 << R_GPT0_GTIOR_NFBEN_Pos);  // filtru de zgomot pe A si B

  GenericIrqCfg_t ecouVolum = {FSP_INVALID_VECTOR, PRIORITATE_ECOU, ELC_EVENT_GPT1_CAPTURE_COMPARE_A};
  GenericIrqCfg_t ecouNota = {FSP_INVALID_VECTOR, PRIORITATE_ECOU, ELC_EVENT_GPT1_CAPTURE_COMPARE_B};
  if (!IRQManager::getInstance().addGenericInterrupt(ecouVolum, laEcouVolum)) return false;
  intrerupereEcouVolum = ecouVolum.irq;
  if (!IRQManager::getInstance().addGenericInterrupt(ecouNota, laEcouNota)) return false;
  intrerupereEcouNota = ecouNota.irq;
  GenericIrqCfg_t masurare = {FSP_INVALID_VECTOR, PRIORITATE_MASURARE, ELC_EVENT_GPT1_COUNTER_OVERFLOW};
  if (!IRQManager::getInstance().addGenericInterrupt(masurare, laPasMasurare)) return false;
  intrerupereMasurare = masurare.irq;

  R_GPT1->GTICASR = 0x0F00;  // GTCCRA <- GTCNT la orice front pe GTIOC1A (biti 8..11)
  R_GPT1->GTICBSR = 0xF000;  // GTCCRB <- GTCNT la orice front pe GTIOC1B (biti 12..15)
  R_GPT1->GTCR |= 1 << R_GPT0_GTCR_CST_Pos;  // porneste numaratoarea
  return true;
}

void trimiteTrig(Senzor &s) {
  R_PORT1->POSR = 1 << s.bitTrig;  // TRIG = 1
  uint32_t start = R_GPT1->GTCNT;
  while (R_GPT1->GTCNT - start < TACTI_TRIG) {}  // 10 us, numarate tot de GPT1
  R_PORT1->PORR = 1 << s.bitTrig;  // TRIG = 0
}

// Rezultatul ecoului de dupa TRIG-ul de acum 15 ms; programul nu asteapta dupa el.
float citesteDistanta(Senzor &s) {
  noInterrupts();
  bool nou = s.ecouNou;
  uint32_t durata = s.durataEcou;
  s.ecouNou = false;
  interrupts();

  if (!nou) return NICIO_DISTANTA;
  return durata / TACTI_PE_CM;
}

float mijlocDintreTrei(float a, float b, float c) {
  if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
  if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
  return c;
}

void uitaCitirile(Senzor &s) {
  s.citireVeche = NICIO_DISTANTA;
  s.citireAnterioara = NICIO_DISTANTA;
  s.distantaNetezita = NICIO_DISTANTA;
}

void adaugaCitire(Senzor &s, float d) {
  float citireBuna = d;
  if (s.citireVeche != NICIO_DISTANTA) citireBuna = mijlocDintreTrei(s.citireVeche, s.citireAnterioara, d);
  s.citireVeche = s.citireAnterioara;
  s.citireAnterioara = d;

  if (s.distantaNetezita == NICIO_DISTANTA) {
    s.distantaNetezita = citireBuna;
    return;
  }

  float miscare = constrain(citireBuna - s.distantaNetezita, -SALT_MAXIM_CM, SALT_MAXIM_CM);

  // miscarile mici (tremuratul senzorului) intra putin, cele mari intra toate
  float catIntra = NETEZIRE_MIN + NETEZIRE_CRESTERE * miscare * miscare;
  if (catIntra > 1) catIntra = 1;
  s.distantaNetezita += catIntra * miscare;
}

// O masurare; tine minte daca e o mana deasupra. Intoarce true daca mana abia a aparut.
bool actualizeazaSenzorul(Senzor &s) {
  float d = citesteDistanta(s);

  if (d == NICIO_DISTANTA || d > DISTANTA_MAX_CM) {
    if (s.ratari < s.ratariPanaLaLiniste) s.ratari++;
    if (s.ratari == s.ratariPanaLaLiniste) {
      s.mana = false;
      uitaCitirile(s);
    }
    return false;
  }

  bool abiaAparuta = !s.mana;
  s.mana = true;
  s.ratari = 0;
  adaugaCitire(s, d);
  return abiaAparuta;
}

float frecventaPentruDistanta(float d) {
  d = constrain(d, DISTANTA_MIN_CM, DISTANTA_MAX_CM);
  float octaveUrcate = NUMAR_OCTAVE * (DISTANTA_MAX_CM - d) / (DISTANTA_MAX_CM - DISTANTA_MIN_CM);
  return FRECVENTA_MIN_HZ * powf(2.0, octaveUrcate);
}

float semitonuriFataDeLa4(float f) {
  return 12.0 * log2f(f / FRECVENTA_LA4);
}

float fractieVolumPentruDistanta(float d) {
  if (d > VOLUM_DISTANTA_MAX_CM) return 0;
  d = constrain(d, DISTANTA_MIN_CM, VOLUM_DISTANTA_MAX_CM);
  float db = VOLUM_DB_LA_MAX * (d - DISTANTA_MIN_CM) / (VOLUM_DISTANTA_MAX_CM - DISTANTA_MIN_CM);
  return powf(10.0, db / 20.0);  // din dB in amplitudine: -6 dB = jumatate, -20 dB = o zecime
}

// cat se aude: fractia data de mana dreapta, din volumul maxim ales cu encoderul (0 .. 1)
float fractieAcum() {
  if (!senzorNota.mana || !senzorVolum.mana) return 0;
  return fractieVolum * volumMaxim / 100.0;
}

int volumAcum() {
  return lroundf(fractieAcum() * 100);
}

void actualizeazaAmplitudinea() {
  amplitudineDorita = lroundf(fractieAcum() * 1024);
}

void masoaraVolumul() {
  actualizeazaSenzorul(senzorVolum);
  if (senzorVolum.mana) fractieVolum = fractieVolumPentruDistanta(senzorVolum.distantaNetezita);
  else fractieVolum = 0;
}

void masoaraNota() {
  bool manaAbiaAparuta = actualizeazaSenzorul(senzorNota);

  if (senzorNota.mana) {
    frecventa = frecventaPentruDistanta(senzorNota.distantaNetezita);

    if (modNote) {
      float semitonuri = semitonuriFataDeLa4(frecventa);
      if (manaAbiaAparuta || fabsf(semitonuri - notaCurenta) > PRAG_SCHIMBARE_NOTA) {
        notaCurenta = lroundf(semitonuri);
      }
      frecventa = FRECVENTA_LA4 * powf(2.0, notaCurenta / 12.0);
    }

    pasDorit = frecventa * PAS_PENTRU_1HZ;
  }

  if (modNote) alunecare = ALUNECARE_NOTE;
  else alunecare = ALUNECARE_CONT;
}

void laSchimbareCLK() {
  if (digitalRead(PIN_ENCODER_CLK) != digitalRead(PIN_ENCODER_DT)) schimbariCLK++;
  else schimbariCLK--;
}

void citesteEncoderul() {
  noInterrupts();
  int schimbari = schimbariCLK;
  schimbariCLK = schimbari % PASI_PE_CLIC;
  interrupts();

  int clicuri = schimbari / PASI_PE_CLIC;
  if (clicuri != 0) {
    volumMaxim = constrain(volumMaxim + clicuri * VOLUM_PAS, 0, 100);
    actualizeazaAmplitudinea();
  }
}

void citesteButonul() {
  bool apasat = (digitalRead(PIN_ENCODER_BUTON) == LOW);

  if (apasat != butonApasatInainte && millis() - ultimaSchimbareButon > PAUZA_BUTON_MS) {
    ultimaSchimbareButon = millis();
    butonApasatInainte = apasat;
    if (apasat) modNote = !modNote;
  }
}

// PCF8574: D4-D7 pe bitii 4-7, iluminare pe bitul 3, E pe 2, RS pe 0.
// Un singur transfer pentru cele doua jumatati ale octetului, cu confirmare I2C.
uint8_t trimiteLCD(uint8_t octet, bool caracter) {
  uint8_t control = LCD_BACKLIGHT | (caracter ? Rs : 0);
  uint8_t sus = (octet & 0xF0) | control;
  uint8_t jos = (octet << 4) | control;
  Wire.beginTransmission(ADRESA_LCD);
  Wire.write(sus);
  Wire.write(sus | En);
  Wire.write(sus);
  Wire.write(jos);
  Wire.write(jos | En);
  Wire.write(jos);
  return Wire.endTransmission();
}

uint8_t scrieRand(int rand, const char *text) {
  uint8_t eroare = trimiteLCD(LCD_SETDDRAMADDR | (rand ? 0x40 : 0), false);
  for (int col = 0; col < 16 && !eroare; col++) {
    eroare = trimiteLCD(text[col], true);
  }
  return eroare;
}

// LED-ul 0 e jos in stanga. Unele module inverseaza sensul pe randurile impare.
int pozitie(int coloana, int rand) {
  if (RANDURI_IN_ZIGZAG && rand % 2) coloana = LATURA - 1 - coloana;
  return rand * LATURA + coloana;
}

void pornesteMatricea() {
  matrice.begin();
  matrice.setBrightness(20);
  for (int c = 0; c < LATURA; c++) {
    matrice.setPixelColor(pozitie(c, 0), matrice.ColorHSV(c * 8192));
  }
  matrice.show();
}

void deseneazaMatricea() {
  if (millis() - ultimaMatrice < PERIOADA_MATRICE_MS) return;
  // show() blocheaza intreruperile circa 2 ms. Lasam loc pentru ecou si urmatorul TRIG.
  uint32_t tacti = R_GPT1->GTCNT;
  if (tacti < 5000 * TACTI_PE_US || tacti > 12000 * TACTI_PE_US) return;
  ultimaMatrice = millis();

  int coloana = 0;
  int inaltime = 0;
  if (senzorNota.mana) {
    // Cate trei semitonuri pe coloana, incepand cu Do4 (9 semitonuri sub La4).
    float semitonuri = semitonuriFataDeLa4(frecventa) + 9.0f;
    coloana = constrain((int)((semitonuri + 0.0001f) / 3), 0, LATURA - 1);
    inaltime = 1 + lroundf(fractieAcum() * (LATURA - 1));
  }
  if (coloana == coloanaAfisata && inaltime == inaltimeAfisata) return;
  coloanaAfisata = coloana;
  inaltimeAfisata = inaltime;

  matrice.clear();
  for (int r = 0; r < inaltime; r++) {
    matrice.setPixelColor(pozitie(coloana, r), matrice.ColorHSV(coloana * 8192));
  }
  matrice.show();
}

void afiseaza() {
  char rand1[17];
  char rand2[17];

  if (senzorNota.mana) {
    int numarNota = NUMAR_MIDI_LA4 + lroundf(semitonuriFataDeLa4(frecventa));
    char nota[5];
    snprintf(nota, sizeof(nota), "%s%d", NUME_NOTE[numarNota % 12], numarNota / 12 - 1);
    int zecimiHz = (int)(frecventa * 10 + 0.5);
    snprintf(rand1, sizeof(rand1), "%-4s %4d.%d Hz  ", nota, zecimiHz / 10, zecimiHz % 10);  // "C#5   554.4 Hz  "
  } else {
    snprintf(rand1, sizeof(rand1), "-- fara mana -- ");
  }

  // "Vol 20/40%  CONT": se aude 20%, maximul din encoder e 40%
  char volume[13];
  snprintf(volume, sizeof(volume), "Vol%3d/%d%%", volumAcum(), volumMaxim);
  snprintf(rand2, sizeof(rand2), "%-12s%s", volume, modNote ? "NOTE" : "CONT");

  static uint8_t eroareLCD = 0;
  if (eroareLCD) {
    lcd.begin(16, 2);
    lcd.backlight();
  }
  eroareLCD = scrieRand(0, rand1);
  if (!eroareLCD) eroareLCD = scrieRand(1, rand2);

  Serial.print(rand1);
  Serial.print(" | ");
  Serial.print(rand2);
  Serial.print(" | nota ");
  if (senzorNota.mana) Serial.print(senzorNota.distantaNetezita, 1);
  else Serial.print("--");
  Serial.print(" cm | volum ");
  if (senzorVolum.mana) Serial.print(senzorVolum.distantaNetezita, 1);
  else Serial.print("--");
  Serial.print(" cm | LED ");
  Serial.print(coloanaAfisata);
  Serial.print(",");
  Serial.print(inaltimeAfisata);
  Serial.print(" | I2C ");
  Serial.println(eroareLCD);
}

// Intreruperea de la GPT1, la fiecare 15 ms. Masurarea nu mai depinde de loop(), deci LCD-ul
// (care tine loop()-ul ocupat sute de ms) nu o mai poate intarzia.
// Senzorii pe rand, ca ecoul unuia sa nu ajunga la celalalt: luam rezultatul celui pornit acum 15 ms,
// apoi il pornim pe celalalt.
void laPasMasurare() {
  R_ICU->IELSR[intrerupereMasurare] &= ~R_ICU_IELSR_IR_Msk;
  ture++;

  if (ultimulTrigLaVolum) masoaraVolumul();
  else masoaraNota();
  ultimulTrigLaVolum = !ultimulTrigLaVolum;
  if (ultimulTrigLaVolum) trimiteTrig(senzorVolum);
  else trimiteTrig(senzorNota);
  actualizeazaAmplitudinea();
}

void setup() {
  Serial.begin(115200);
  pornesteMatricea();
  lcd.init();  // apeleaza deja Wire.begin()
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Theremin SIO");

  FspTimer::set_timer_is_used(GPT_TIMER, 1);  // GPT1 e al senzorilor, sunetul ia alt timer
  if (!pornesteTimerulSenzorilor()) {
    Serial.println("Eroare: nu am putut porni GPT1 pentru senzori");
  }

  pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DT, INPUT_PULLUP);
  pinMode(PIN_ENCODER_BUTON, INPUT_PULLUP);
  delay(5);
  butonApasatInainte = (digitalRead(PIN_ENCODER_BUTON) == LOW);  // un buton tinut la pornire nu schimba modul
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_CLK), laSchimbareCLK, CHANGE);

  for (int i = 0; i < 256; i++) {
    sinus[i] = lroundf(2047 * sinf(2 * PI * i / 256));
  }

  analogWriteResolution(12);
  analogWrite(DAC, 0);
  if (!pornesteSunetul()) {
    Serial.println("Eroare: nu am gasit un timer liber pentru sunet");
  }
  delay(600);
  matrice.clear();
  matrice.show();
  inaltimeAfisata = coloanaAfisata = 0;
}

void loop() {
  citesteEncoderul();
  citesteButonul();
  deseneazaMatricea();

  if (millis() - ultimaAfisare >= PERIOADA_AFISARE_MS) {
    ultimaAfisare = millis();
    afiseaza();
  }
}
