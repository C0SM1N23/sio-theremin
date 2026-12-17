// Theremin cu doi senzori HC-SR04 - Arduino UNO R4 WiFi
//
// Mana stanga alege nota (mai aproape = mai inalt), mana dreapta alege volumul (mai aproape = mai tare).
// Encoderul alege volumul maxim, iar butonul lui schimba intre modul CONT si modul NOTE.
// LCD-ul arata nota si volumul. Pe matrice, coloana aprinsa arata nota, iar inaltimea ei volumul.
//
// Pinii:  D4 / D2 = Trig / Echo, senzorul de nota      D5 / D3 = Trig / Echo, senzorul de volum
//         D8 / D9 / D7 = CLK / DT / SW, encoderul      A4 / A5 = SDA / SCL, LCD-ul
//         D6 = DIN, matricea                           A0 = sunetul, spre amplificator

#include <Arduino.h>
#include <LiquidCrystal_I2C.h>
#include <Adafruit_NeoPixel.h>
#include <FspTimer.h>    // timerul care cere puncte noi pentru sunet
#include <IRQManager.h>  // leaga evenimentele timerului GPT1 de functiile noastre
#include <math.h>

// --- Pinii ---

// Senzorii merg prin registri, deci ne trebuie numerele pinilor in portul 1 (P104 ... P107)
const int BIT_TRIG_NOTA = 6;   // D4
const int BIT_ECHO_NOTA = 4;   // D2, intrarea B a timerului GPT1
const int BIT_TRIG_VOLUM = 7;  // D5
const int BIT_ECHO_VOLUM = 5;  // D3, intrarea A a timerului GPT1

const int PIN_ENCODER_CLK = 8;  // pe D8, pentru ca D9 nu poate da intreruperi
const int PIN_ENCODER_DT = 9;
const int PIN_ENCODER_BUTON = 7;
const int PIN_MATRICE = 6;

// --- Nota si volumul ---

const float DISTANTA_MIN_CM = 5;
const float DISTANTA_MAX_CM = 50;        // nota: Do4 la 50 cm, Do6 la 5 cm
const float VOLUM_DISTANTA_MAX_CM = 40;  // volumul: maxim la 5 cm, -30 dB la 40 cm, mai sus liniste
const float FRECVENTA_DO4 = 261.63;
const float FRECVENTA_LA4 = 440.0;
const int NUMAR_LA4 = 69;  // numarul notei La4 in MIDI; din el aflam numele si octava notei
const char *NUME_NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

// --- Masurarea ---

// Timerul GPT1 numara cu 48 MHz si o ia de la 0 la fiecare 15 ms. Atunci pornim un singur senzor,
// pe rand, ca ecoul unuia sa nu ajunga la celalalt.
const uint32_t TACTI_15_MS = 48 * 15000;
const float TACTI_PE_CM = 48 * 58.0;  // sunetul face 58 us pentru fiecare cm, dus si intors
const float NETEZIRE = 0.3;           // cat din schimbarea distantei luam la fiecare masurare
const float SALT_MAXIM_CM = 8;        // o citire gresita nu poate muta mana mai mult de atat

// --- Sunetul ---

const float PUNCTE_PE_SECUNDA = 48000;
const float PAS_PENTRU_1HZ = 4294967296.0 / PUNCTE_PE_SECUNDA;  // o unda intreaga inseamna 2^32
const int MIJLOC_DAC = 2048;  // DAC-ul merge de la 0 la 4095; sunetul oscileaza in jurul mijlocului

// --- Ce tine minte programul ---

struct Senzor {
  int bitTrig;
  int bitEcho;
  int ratariPermise;  // dupa atatea masurari ratate la rand, zicem ca mana a plecat

  // scrise de intreruperea ecoului
  volatile bool ecouInceput;
  volatile uint32_t inceputEcou;
  volatile uint32_t durataEcou;  // in tacti de 48 MHz
  volatile bool ecouNou;

  // calculate din masurari
  volatile bool mana;
  int ratari;
  float distanta;  // netezita, in cm
};

// mana dreapta se misca mai mult si pierde mai des ecoul, deci are voie la mai multe ratari
Senzor senzorNota = {BIT_TRIG_NOTA, BIT_ECHO_NOTA, 6};
Senzor senzorVolum = {BIT_TRIG_VOLUM, BIT_ECHO_VOLUM, 12};
bool randulVolumului = false;
IRQn_Type intrerupereEcouNota;
IRQn_Type intrerupereEcouVolum;
IRQn_Type intrerupereMasurare;

// ce alege cantaretul
volatile float frecventa = FRECVENTA_DO4;
volatile float fractieVolum = 0;  // 0 .. 1, din mana dreapta
volatile int volumMaxim = 40;     // 0 .. 100, din encoder
volatile bool modNote = false;
int notaCurenta = 0;              // in semitonuri fata de La4

// sunetul: ce vrem sa se auda si ce se aude acum
FspTimer timerSunet;
int sinus[256];
uint32_t faza = 0;
volatile int pasDorit = 0;
int pasAcum = 0;
volatile int amplitudineDorita = 0;  // 0 .. 1024
int amplitudineAcum = 0;

volatile int schimbariCLK = 0;
bool apasatInainte = false;
unsigned long ultimaSchimbareButon = 0;

LiquidCrystal_I2C lcd(0x27, 16, 2);  // unele module au adresa 0x3F
char peEcran[2][17];                 // ce e acum pe LCD, ca sa nu trimitem iar aceleasi litere
Adafruit_NeoPixel matrice(64, PIN_MATRICE, NEO_GRB + NEO_KHZ800);
int coloanaPeMatrice = -1;
int inaltimePeMatrice = -1;
unsigned long ultimaAfisare = 0;

// --- Sunetul ---

// De 48000 de ori pe secunda: urmatorul punct al sunetului.
void punctNou(timer_callback_args_t *) {
  // volumul se schimba cate putin, altfel difuzorul ar pocni
  if (amplitudineAcum < amplitudineDorita) amplitudineAcum++;
  else if (amplitudineAcum > amplitudineDorita) amplitudineAcum--;

  // nota aluneca spre cea dorita; in liniste putem sari direct la ea
  if (amplitudineAcum == 0) pasAcum = pasDorit;
  else pasAcum += (pasDorit - pasAcum) / 1024;

  // primii 8 biti ai fazei spun unde am ajuns in unda, deci ce punct din tabel urmeaza
  faza += pasAcum;
  R_DAC->DADR[0] = MIJLOC_DAC + sinus[faza >> 24] * amplitudineAcum / 1024;  // analogWrite() e prea lent aici
}

void pornesteSunetul() {
  // o unda calculata dinainte, ca sa nu pierdem timp la fiecare punct
  for (int i = 0; i < 256; i++) {
    sinus[i] = lroundf(2047 * sinf(2 * PI * i / 256));
  }
  analogWriteResolution(12);
  analogWrite(DAC, MIJLOC_DAC);  // doar ca sa porneasca DAC-ul; mai departe scriem direct in registrul lui

  // un timer liber cheama punctNou() de 48000 de ori pe secunda
  uint8_t tipTimer;
  int8_t canal = FspTimer::get_available_timer(tipTimer);
  timerSunet.begin(TIMER_MODE_PERIODIC, tipTimer, canal, PUNCTE_PE_SECUNDA, 0.0f, punctNou);
  timerSunet.setup_overflow_irq(2);  // prioritatea cea mai mare dintre ale noastre: o intarziere s-ar auzi
  timerSunet.open();
  timerSunet.start();
}

// --- Senzorii ---

// Timerul a notat deja momentul, deci nu conteaza daca ajungem aici putin mai tarziu.
void ecouPrins(Senzor &s, uint32_t moment) {
  if (R_PORT1->PIDR & (1 << s.bitEcho)) {  // PIDR: Echo e pe 1, deci abia a urcat si sunetul a plecat
    s.inceputEcou = moment;
    s.ecouInceput = true;
  } else if (s.ecouInceput) {              // Echo a coborat: ecoul s-a intors
    s.durataEcou = moment - s.inceputEcou;
    s.ecouInceput = false;
    s.ecouNou = true;
  }
}

void laEcouNota() {
  R_ICU->IELSR[intrerupereEcouNota] &= ~R_ICU_IELSR_IR_Msk;  // stergem cererea, altfel intreruperea ar veni la nesfarsit
  ecouPrins(senzorNota, R_GPT1->GTCCR[1]);                   // GTCCRB: momentul notat pentru senzorul de nota
}

void laEcouVolum() {
  R_ICU->IELSR[intrerupereEcouVolum] &= ~R_ICU_IELSR_IR_Msk;
  ecouPrins(senzorVolum, R_GPT1->GTCCR[0]);                  // GTCCRA
}

// Un impuls de 10 us pe Trig porneste o masurare.
void trimiteTrig(Senzor &s) {
  R_PORT1->POSR = 1 << s.bitTrig;  // POSR pune pinul pe 1, fara sa-i atinga pe ceilalti
  delayMicroseconds(10);
  R_PORT1->PORR = 1 << s.bitTrig;  // PORR il pune inapoi pe 0
}

// Ia ultima masurare. O singura masurare ratata nu inseamna ca mana a plecat.
void actualizeazaSenzorul(Senzor &s) {
  bool nou = s.ecouNou;
  s.ecouNou = false;
  float d = s.durataEcou / TACTI_PE_CM;

  if (!nou || d > DISTANTA_MAX_CM) {
    s.ratari++;
    if (s.ratari >= s.ratariPermise) s.mana = false;
    return;
  }

  // mana abia a aparut: nu pornim de la distanta veche; altfel luam doar o parte din schimbare
  if (!s.mana) s.distanta = d;
  else s.distanta += NETEZIRE * constrain(d - s.distanta, -SALT_MAXIM_CM, SALT_MAXIM_CM);
  s.mana = true;
  s.ratari = 0;
}

// --- De la distanta la nota si volum ---

// Fiecare centimetru urca nota cu acelasi interval: doua octave pe 45 cm.
float frecventaPentruDistanta(float d) {
  d = constrain(d, DISTANTA_MIN_CM, DISTANTA_MAX_CM);
  return FRECVENTA_DO4 * powf(2, 2 * (DISTANTA_MAX_CM - d) / (DISTANTA_MAX_CM - DISTANTA_MIN_CM));
}

float semitonuriFataDeLa4(float f) {
  return 12 * log2f(f / FRECVENTA_LA4);
}

// Volumul se aude in decibeli: 0 dB la 5 cm, -30 dB la 40 cm.
float fractieVolumPentruDistanta(float d) {
  if (d > VOLUM_DISTANTA_MAX_CM) return 0;
  d = constrain(d, DISTANTA_MIN_CM, VOLUM_DISTANTA_MAX_CM);
  float db = -30 * (d - DISTANTA_MIN_CM) / (VOLUM_DISTANTA_MAX_CM - DISTANTA_MIN_CM);
  return powf(10, db / 20);  // din decibeli in amplitudine: -6 dB inseamna jumatate
}

// Cat se aude acum, intre 0 si 1: mana dreapta si encoderul impreuna.
float fractieAcum() {
  if (!senzorNota.mana || !senzorVolum.mana) return 0;
  return fractieVolum * volumMaxim / 100.0;
}

void masoaraNota() {
  actualizeazaSenzorul(senzorNota);
  if (!senzorNota.mana) return;

  float f = frecventaPentruDistanta(senzorNota.distanta);
  if (modNote) {
    // schimbam nota doar cand mana a trecut clar spre alta, altfel ar sari inainte si inapoi
    float semitonuri = semitonuriFataDeLa4(f);
    if (fabsf(semitonuri - notaCurenta) > 0.7) notaCurenta = lroundf(semitonuri);
    f = FRECVENTA_LA4 * powf(2, notaCurenta / 12.0);
  }

  // punctNou() asculta de pasDorit, iar LCD-ul si matricea de frecventa
  frecventa = f;
  pasDorit = f * PAS_PENTRU_1HZ;
}

void masoaraVolumul() {
  actualizeazaSenzorul(senzorVolum);
  if (senzorVolum.mana) fractieVolum = fractieVolumPentruDistanta(senzorVolum.distanta);
  else fractieVolum = 0;
}

// La fiecare 15 ms: citim senzorul pornit data trecuta, apoi il pornim pe celalalt.
void laPasMasurare() {
  R_ICU->IELSR[intrerupereMasurare] &= ~R_ICU_IELSR_IR_Msk;
  // un ecou care inca nu s-a terminat vine de departe, nu de la mana
  senzorNota.ecouInceput = false;
  senzorVolum.ecouInceput = false;

  // senzorii merg pe rand: cel pornit acum 15 ms a terminat, il pornim pe celalalt
  if (randulVolumului) {
    masoaraVolumul();
    trimiteTrig(senzorNota);
  } else {
    masoaraNota();
    trimiteTrig(senzorVolum);
  }
  randulVolumului = !randulVolumului;

  amplitudineDorita = fractieAcum() * 1024;  // punctNou() se apropie singur de ea
}

// --- Timerul GPT1 ---

// PmnPFS alege ce face pinul. PMR = 1 il da unui periferic, iar PSEL = 3 alege timerul GPT.
void pinPeGpt1(int bit) {
  R_PFS->PORT[1].PIN[bit].PmnPFS = 0;  // manualul cere intai PMR = 0, abia apoi PSEL si PMR = 1
  R_PFS->PORT[1].PIN[bit].PmnPFS = (3 << R_PFS_PORT_PIN_PmnPFS_PSEL_Pos) | (1 << R_PFS_PORT_PIN_PmnPFS_PMR_Pos);
}

// De acum, placa cheama singura functia data, de fiecare data cand apare evenimentul.
IRQn_Type leagaIntreruperea(elc_event_t eveniment, int prioritate, void (*functie)()) {
  GenericIrqCfg_t setari = {FSP_INVALID_VECTOR, (uint8_t)prioritate, eveniment};
  IRQManager::getInstance().addGenericInterrupt(setari, functie);
  return setari.irq;
}

void pornesteSenzorii() {
  FspTimer::set_timer_is_used(GPT_TIMER, 1);  // ca sunetul sa nu ia si el GPT1

  // Trig: PORR ii pune pe 0, apoi PDR ii face iesiri
  R_PORT1->PORR = (1 << BIT_TRIG_NOTA) | (1 << BIT_TRIG_VOLUM);
  R_PORT1->PDR |= (1 << BIT_TRIG_NOTA) | (1 << BIT_TRIG_VOLUM);

  // Echo: pinii ii dam timerului. PmnPFS e protejat la scriere; PWPR scoate protectia si o pune la loc.
  R_PMISC->PWPR = 0;                            // intai B0WI = 0, ca sa putem schimba PFSWE
  R_PMISC->PWPR = 1 << R_PMISC_PWPR_PFSWE_Pos;  // PFSWE = 1: se poate scrie in PmnPFS
  pinPeGpt1(BIT_ECHO_NOTA);
  pinPeGpt1(BIT_ECHO_VOLUM);
  R_PMISC->PWPR = 0;
  R_PMISC->PWPR = 1 << R_PMISC_PWPR_B0WI_Pos;   // protectia inapoi

  // Timerul: dupa pornirea placii e oprit, ca sa nu consume curent. MSTPD5 = 0 il porneste.
  R_MSTP->MSTPCRD &= ~(1 << R_MSTP_MSTPCRD_MSTPD5_Pos);
  R_GPT1->GTCR = 0;                // oprit cat il setam; numara simplu, cu 48 MHz
  R_GPT1->GTUDDTYC = 1;            // numara in sus
  R_GPT1->GTPR = TACTI_15_MS - 1;  // pana unde numara: o ia de la 0 la fiecare 15 ms
  R_GPT1->GTIOR = (1 << R_GPT0_GTIOR_NFAEN_Pos) | (1 << R_GPT0_GTIOR_NFBEN_Pos);  // filtru: ignora impulsurile foarte scurte

  // La fiecare front pe Echo, timerul copiaza singur numaratoarea intr-un registru
  R_GPT1->GTICASR = 0x0F00;  // noteaza momentul in GTCCRA cand se schimba Echo de la volum
  R_GPT1->GTICBSR = 0xF000;  // noteaza momentul in GTCCRB cand se schimba Echo de la nota

  // Ecoul trece inaintea masurarii (3 fata de 4), iar sunetul (2) inaintea amandurora
  intrerupereEcouVolum = leagaIntreruperea(ELC_EVENT_GPT1_CAPTURE_COMPARE_A, 3, laEcouVolum);
  intrerupereEcouNota = leagaIntreruperea(ELC_EVENT_GPT1_CAPTURE_COMPARE_B, 3, laEcouNota);
  intrerupereMasurare = leagaIntreruperea(ELC_EVENT_GPT1_COUNTER_OVERFLOW, 4, laPasMasurare);

  R_GPT1->GTCR |= 1 << R_GPT0_GTCR_CST_Pos;  // CST = 1: incepe numaratoarea
}

// --- Encoderul ---

// DT ne spune incotro am rotit: intr-un sens e diferit de CLK, in celalalt e la fel.
void laSchimbareCLK() {
  if (digitalRead(PIN_ENCODER_CLK) != digitalRead(PIN_ENCODER_DT)) schimbariCLK++;
  else schimbariCLK--;
}

void citesteEncoderul() {
  // cat timp citim, intreruperea nu are voie sa schimbe numaratoarea
  noInterrupts();
  int clicuri = schimbariCLK / 2;  // CLK se schimba de doua ori la un clic
  schimbariCLK -= clicuri * 2;
  interrupts();

  volumMaxim = constrain(volumMaxim + clicuri * 5, 0, 100);
}

void citesteButonul() {
  bool apasat = (digitalRead(PIN_ENCODER_BUTON) == LOW);

  // contactul tremura cateva milisecunde, asa ca dupa o schimbare asteptam 50 ms
  if (apasat != apasatInainte && millis() - ultimaSchimbareButon > 50) {
    ultimaSchimbareButon = millis();
    apasatInainte = apasat;
    if (apasat) modNote = !modNote;
  }
}

// --- LCD-ul si matricea ---

// LCD-ul e lent, asa ca trimitem doar literele care s-au schimbat.
void scrieRand(int rand, const char *text) {
  for (int i = 0; i < 16; i++) {
    if (text[i] == peEcran[rand][i]) continue;
    lcd.setCursor(i, rand);
    lcd.write(text[i]);
    peEcran[rand][i] = text[i];
  }
}

void afiseaza() {
  char rand1[17];
  char rand2[17];

  // primul rand: nota si frecventa, de exemplu "C#5   554.4 Hz  "
  if (senzorNota.mana) {
    float f = frecventa;
    int numarNota = NUMAR_LA4 + lroundf(semitonuriFataDeLa4(f));
    char nota[5];
    snprintf(nota, sizeof(nota), "%s%d", NUME_NOTE[numarNota % 12], numarNota / 12 - 1);
    int zecimiHz = lroundf(f * 10);  // fara float in snprintf, ca sa nu marim programul
    snprintf(rand1, sizeof(rand1), "%-4s %4d.%d Hz  ", nota, zecimiHz / 10, zecimiHz % 10);
  } else {
    snprintf(rand1, sizeof(rand1), "-- fara mana -- ");
  }

  // al doilea rand, de exemplu "Vol 20/40%  CONT": acum se aude 20%, iar maximul ales e 40%
  char volum[13];
  snprintf(volum, sizeof(volum), "Vol%3d/%d%%", (int)lroundf(fractieAcum() * 100), volumMaxim);
  snprintf(rand2, sizeof(rand2), "%-12s%s", volum, modNote ? "NOTE" : "CONT");

  scrieRand(0, rand1);
  scrieRand(1, rand2);
}

// LED-ul 0 e jos, in stanga, iar LED-urile merg rand dupa rand (laboratorul 5).
int pozitie(int coloana, int rand) {
  return rand * 8 + coloana;
}

// Cat timp trimite culorile, show() opreste intreruperile cam 2 ms, deci si sunetul.
// De aceea trimitem doar cand s-a schimbat ceva.
void deseneazaMatricea() {
  // fara mana, matricea e stinsa; cu mana, macar un LED arata unde e nota
  int coloana = 0;
  int inaltime = 0;
  if (senzorNota.mana) {
    coloana = constrain((int)(semitonuriFataDeLa4(frecventa) + 9) / 3, 0, 7);  // Do4 e cu 9 semitonuri sub La4
    inaltime = 1 + lroundf(fractieAcum() * 7);
  }
  if (coloana == coloanaPeMatrice && inaltime == inaltimePeMatrice) return;
  coloanaPeMatrice = coloana;
  inaltimePeMatrice = inaltime;

  matrice.clear();
  for (int rand = 0; rand < inaltime; rand++) {
    matrice.setPixelColor(pozitie(coloana, rand), matrice.ColorHSV(coloana * 8192));  // fiecare coloana are culoarea ei
  }
  matrice.show();
}

// --- Jocul: nimereste nota ---

// Notele au numere: Do4 = 60, Do#4 = 61, ... La4 = 69, ... Do6 = 84.
int notaCeruta = 67;
int puncte = 0;
unsigned long nimeritaDin = 0;  // de cand tinem nota buna

void joaca() {
  int notaCantata = NUMAR_LA4 + lroundf(semitonuriFataDeLa4(frecventa));

  // cat timp nu e nota buna, cronometrul o ia mereu de la capat
  if (!senzorNota.mana || notaCantata != notaCeruta) nimeritaDin = millis();

  if (millis() - nimeritaDin > 1000) {  // am tinut nota o secunda
    puncte++;
    notaCeruta = random(61, 85);
    nimeritaDin = millis();
  }

  char nota[5], rand1[17], rand2[17];
  snprintf(nota, sizeof(nota), "%s%d", NUME_NOTE[notaCeruta % 12], notaCeruta / 12 - 1);
  snprintf(rand1, sizeof(rand1), "Canta: %-9s", nota);
  snprintf(rand2, sizeof(rand2), "Puncte: %-8d", puncte);
  scrieRand(0, rand1);
  scrieRand(1, rand2);
}

// --- Programul ---

void setup() {
  // encoderul: rezistoarele interne tin pinii pe 1 cat timp contactele sunt deschise
  pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DT, INPUT_PULLUP);
  pinMode(PIN_ENCODER_BUTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENCODER_CLK), laSchimbareCLK, CHANGE);

  lcd.init();
  lcd.backlight();
  matrice.begin();
  matrice.setBrightness(20);  // din 255; e destul de luminos si nu trage mult curent din USB

  pornesteSenzorii();
  pornesteSunetul();
}

// Senzorii si sunetul merg singuri, prin intreruperi. Aici raman encoderul, butonul si afisajele.
void loop() {
  citesteEncoderul();
  citesteButonul();

  // de 5 ori pe secunda e destul pentru ochi, iar sunetul e intrerupt mai rar
  if (millis() - ultimaAfisare >= 200) {
    ultimaAfisare = millis();
    joaca();
    deseneazaMatricea();
  }
}
