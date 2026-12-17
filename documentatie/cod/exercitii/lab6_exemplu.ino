// Exemplu: un timer care numara singur

#include <Arduino.h>
#include <FspTimer.h>

void setup() {
  Serial.begin(115200);
  FspTimer::set_timer_is_used(GPT_TIMER, 1);  // altfel Arduino l-ar putea folosi la altceva

  R_MSTP->MSTPCRD &= ~(1 << R_MSTP_MSTPCRD_MSTPD5_Pos);  // dupa pornirea placii, timerul e oprit
  R_GPT1->GTCR = 0;                          // nu numara pana nu terminam setarile
  R_GPT1->GTUDDTYC = 1;                      // numara in sus
  R_GPT1->GTPR = 48000000 - 1;               // pana la cat numara
  R_GPT1->GTCNT = 0;                         // de unde porneste
  R_GPT1->GTCR |= 1 << R_GPT0_GTCR_CST_Pos;  // acum poate porni
}

// De 10 ori pe secunda scriem la cat a ajuns numaratoarea.
void loop() {
  Serial.println(R_GPT1->GTCNT);
  delay(100);
}
