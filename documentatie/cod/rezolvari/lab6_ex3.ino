// Exercitiul 6.3: cine tine mana mai nemiscata?

#include <Arduino.h>
#include <FspTimer.h>
#include <IRQManager.h>

const int BIT_TRIG = 6;   // D4 = P106
const int BIT_ECHO = 4;   // D2 = P104, intrarea B a timerului GPT1
const int PSEL_GPT1 = 3;  // in tabelul pinilor din manual, 3 inseamna timerul GPT

const double TACTI_PE_US = 48.0;      // timerul numara cu 48 MHz
const uint32_t TACTI_TRIG = 48 * 10;  // 10 us
const double ECOU_US_PE_CM = 58.0;    // dus si intors

IRQn_Type intrerupereEcou;
IRQn_Type intrerupereMasurare;

// scrise de laEcou() si citite in loop(), deci volatile
volatile bool ecouInceput = false;
volatile uint32_t inceputEcou = 0;  // cat arata timerul cand a inceput ecoul
volatile uint32_t durataEcou = 0;   // in tacti de 48 MHz
volatile bool ecouNou = false;      // masurare inca necitita

// Momentul e deja notat de timer, deci nu conteaza daca ajungem aici putin mai tarziu.
void laEcou() {
  R_ICU->IELSR[intrerupereEcou] &= ~R_ICU_IELSR_IR_Msk;  // altfel intreruperea vine la nesfarsit
  uint32_t moment = R_GPT1->GTCCR[1];                    // GTCCRB

  if (R_PORT1->PIDR & (1 << BIT_ECHO)) {  // a inceput ecoul
    inceputEcou = moment;
    ecouInceput = true;
  } else if (ecouInceput) {               // s-a terminat
    ecouInceput = false;
    durataEcou = moment - inceputEcou;
    ecouNou = true;
  }
}

// La fiecare 30 ms, cand timerul o ia de la 0.
void laMasurare() {
  R_ICU->IELSR[intrerupereMasurare] &= ~R_ICU_IELSR_IR_Msk;
  ecouInceput = false;  // un ecou neterminat pana acum vine de departe, nu de la mana

  R_PORT1->POSR = 1 << BIT_TRIG;
  uint32_t start = R_GPT1->GTCNT;  // GTCNT: la cat a ajuns timerul
  while (R_GPT1->GTCNT - start < TACTI_TRIG) {}  // 10 us
  R_PORT1->PORR = 1 << BIT_TRIG;
}

void pornesteSenzorul() {
  FspTimer::set_timer_is_used(GPT_TIMER, 1);  // altfel Arduino l-ar putea folosi la altceva

  // Trig: intai pe 0 (PORR), apoi iesire (PDR)
  R_PORT1->PORR = 1 << BIT_TRIG;
  R_PORT1->PDR |= 1 << BIT_TRIG;

  // Dam pinul Echo timerului. Setarile pinilor sunt protejate, PWPR scoate protectia si o pune la loc.
  R_PMISC->PWPR = 0;                            // intai B0WI = 0, ca sa putem schimba PFSWE
  R_PMISC->PWPR = 1 << R_PMISC_PWPR_PFSWE_Pos;  // PFSWE = 1: se poate scrie in PmnPFS
  R_PFS->PORT[1].PIN[BIT_ECHO].PmnPFS = 0;      // manualul cere intai PMR = 0
  R_PFS->PORT[1].PIN[BIT_ECHO].PmnPFS =         // apoi PSEL = 3 (timerul) si PMR = 1
      (PSEL_GPT1 << R_PFS_PORT_PIN_PmnPFS_PSEL_Pos) | (1 << R_PFS_PORT_PIN_PmnPFS_PMR_Pos);
  R_PMISC->PWPR = 0;
  R_PMISC->PWPR = 1 << R_PMISC_PWPR_B0WI_Pos;   // protectia inapoi

  R_MSTP->MSTPCRD &= ~(1 << R_MSTP_MSTPCRD_MSTPD5_Pos);  // dupa pornirea placii, timerul e oprit

  R_GPT1->GTCR = 0;            // nu numara pana nu terminam setarile
  R_GPT1->GTUDDTYC = 1;        // numara in sus
  R_GPT1->GTPR = 1440000 - 1;  // 30 ms la 48 MHz
  R_GPT1->GTCNT = 0;           // de unde porneste
  R_GPT1->GTIOR = 1 << R_GPT0_GTIOR_NFBEN_Pos;  // nu ia in seama impulsurile foarte scurte

  // cand timerul noteaza un moment in GTCCRB, placa cheama laEcou(); prioritatea 3, inaintea masurarii
  GenericIrqCfg_t ecou = {FSP_INVALID_VECTOR, 3, ELC_EVENT_GPT1_CAPTURE_COMPARE_B};
  IRQManager::getInstance().addGenericInterrupt(ecou, laEcou);
  intrerupereEcou = ecou.irq;
  // cand timerul trece prin 0, placa cheama laMasurare(); prioritatea 4
  GenericIrqCfg_t masurare = {FSP_INVALID_VECTOR, 4, ELC_EVENT_GPT1_COUNTER_OVERFLOW};
  IRQManager::getInstance().addGenericInterrupt(masurare, laMasurare);
  intrerupereMasurare = masurare.irq;

  R_GPT1->GTICBSR = 0xF000;                  // noteaza momentul in GTCCRB cand se schimba Echo
  R_GPT1->GTCR |= 1 << R_GPT0_GTCR_CST_Pos;  // acum poate porni
}

void setup() {
  Serial.begin(115200);
  pornesteSenzorul();
}

void loop() {
  Serial.println("Tineti mana nemiscata 5 secunde. Start!");
  float minim = 1000;
  float maxim = 0;
  unsigned long start = millis();

  // 5 secunde tinem minte cea mai mica si cea mai mare distanta
  while (millis() - start < 5000) {
    if (ecouNou) {
      ecouNou = false;
      float distanta = durataEcou / TACTI_PE_US / ECOU_US_PE_CM;
      if (distanta < minim) minim = distanta;
      if (distanta > maxim && distanta < 50) maxim = distanta;  // peste 50 cm nu mai e mana
    }
  }

  // cat de mult s-a miscat mana intre timp
  Serial.print("V-ati miscat cu ");
  Serial.print(maxim - minim, 1);
  Serial.println(" cm");
  delay(3000);
}
