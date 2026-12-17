// DE COMPLETAT: 3 locuri marcate cu TODO
// Exercitiul 6.1: timerul porneste singur o masurare la fiecare 30 ms
// Senzorul HC-SR04: Trig la D4, Echo la D2, VCC la 5V, GND la GND

#include <Arduino.h>
#include <FspTimer.h>
#include <IRQManager.h>

const int PIN_ECHO = 2;
const int BIT_TRIG = 6;               // D4 = P106
const uint32_t TACTI_TRIG = 48 * 10;  // 10 us

IRQn_Type intrerupereMasurare;

// La fiecare 30 ms, cand timerul o ia de la 0.
void laMasurare() {
  R_ICU->IELSR[intrerupereMasurare] &= ~R_ICU_IELSR_IR_Msk;  // altfel intreruperea vine la nesfarsit

  // TODO 1: puneti Trig pe 1 (cu POSR; mai jos se vede cum se pune pe 0)

  uint32_t start = R_GPT1->GTCNT;  // GTCNT: la cat a ajuns timerul
  while (R_GPT1->GTCNT - start < TACTI_TRIG) {}  // 10 us
  R_PORT1->PORR = 1 << BIT_TRIG;
}

void pornesteTimerul() {
  FspTimer::set_timer_is_used(GPT_TIMER, 1);  // altfel Arduino l-ar putea folosi la altceva
  R_PORT1->PDR |= 1 << BIT_TRIG;  // PDR: Trig e iesire

  R_MSTP->MSTPCRD &= ~(1 << R_MSTP_MSTPCRD_MSTPD5_Pos);  // dupa pornirea placii, timerul e oprit
  R_GPT1->GTCR = 0;            // nu numara pana nu terminam setarile
  R_GPT1->GTUDDTYC = 1;        // numara in sus
  // TODO 2: scrieti in GTPR numarul pentru care timerul trece prin 0 la fiecare 30 ms

  R_GPT1->GTCNT = 0;           // de unde porneste

  // cand timerul trece prin 0, placa cheama laMasurare(); prioritatea 4
  GenericIrqCfg_t masurare = {FSP_INVALID_VECTOR, 4, ELC_EVENT_GPT1_COUNTER_OVERFLOW};
  IRQManager::getInstance().addGenericInterrupt(masurare, laMasurare);
  intrerupereMasurare = masurare.irq;

  // TODO 3: porniti numaratoarea (bitul CST din GTCR)

}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ECHO, INPUT);
  pornesteTimerul();
}

// Distanta, ca la 4.1, de cinci ori pe secunda.
void loop() {
  long durata = pulseIn(PIN_ECHO, HIGH, 60000);  // ecoul il masuram deocamdata tot cu pulseIn()
  Serial.print(durata / 58.0, 1);
  Serial.println(" cm");
  delay(200);
}
