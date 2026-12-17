// DE COMPLETAT: 3 locuri marcate cu TODO
// Exercitiul 7.2: nota La fara biblioteca, punct cu punct, prin registrul DAC-ului

#include <Arduino.h>
#include <FspTimer.h>
#include <math.h>

const float PUNCTE_PE_SECUNDA = 48000.0;
const double FAZA_O_PERIOADA = 4294967296.0;  // o unda intreaga
const int MIJLOC_DAC = 2048;                  // sunetul oscileaza in jurul lui
const int AMPLITUDINE = 800;                  // peste 2047 nu mai incape in DAC

int sinus[256];             // o unda calculata dinainte, ca sa nu pierdem timp la fiecare punct
volatile uint32_t pas = 0;  // de el depinde nota
uint32_t faza = 0;
FspTimer timerSunet;

// De 48000 de ori pe secunda, urmatorul punct al sunetului.
void punctNou(timer_callback_args_t *) {
  // TODO 1: cresteti faza cu pas

  int punct = 0;  // TODO 2: luati primii 8 biti ai fazei, ca sa iasa un numar intre 0 si 255
  R_DAC->DADR[0] = MIJLOC_DAC + sinus[punct] * AMPLITUDINE / 1000;  // DADR0: valoarea scoasa la A0, 0 .. 4095
}

// Un timer liber cheama punctNou() de 48000 de ori pe secunda.
void pornesteSunetul() {
  uint8_t tipTimer;
  int8_t canal = FspTimer::get_available_timer(tipTimer);
  timerSunet.begin(TIMER_MODE_PERIODIC, tipTimer, canal, PUNCTE_PE_SECUNDA, 0.0f, punctNou);
  timerSunet.setup_overflow_irq(2);  // prioritatea 2: o intarziere s-ar auzi
  timerSunet.open();
  timerSunet.start();
}

void setup() {
  // o unda intreaga, impartita in 256 de puncte
  for (int i = 0; i < 256; i++) {
    sinus[i] = lroundf(1000 * sinf(2 * PI * i / 256));
  }

  // faza trebuie sa faca 440 de ture pe secunda
  float frecventa = 440.0;
  // TODO 3: calculati pas, ca sinusoida sa se repete de 440 de ori pe secunda


  analogWriteResolution(12);
  analogWrite(DAC, MIJLOC_DAC);  // doar ca sa porneasca DAC-ul
  pornesteSunetul();
}

void loop() {}
