// Exercitiul 7.3: cutia muzicala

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
  faza += pas;
  int punct = faza >> 24;  // unde am ajuns in unda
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

  float frecventa = 440.0;
  pas = frecventa * FAZA_O_PERIOADA / PUNCTE_PE_SECUNDA;

  analogWriteResolution(12);
  analogWrite(DAC, MIJLOC_DAC);  // doar ca sa porneasca DAC-ul
  pornesteSunetul();
}

const float NOTA_DO = 261.63, NOTA_RE = 293.66, NOTA_MI = 329.63, NOTA_FA = 349.23, NOTA_SOL = 392.00;
const float PAUZA = 0;

// PAUZA = 0 Hz: pas ramane 0, deci nu se aude nimic
const float MELODIE[] = {
  NOTA_DO, NOTA_RE, NOTA_MI, NOTA_DO,  NOTA_DO, NOTA_RE, NOTA_MI, NOTA_DO,
  NOTA_MI, NOTA_FA, NOTA_SOL, PAUZA,   NOTA_MI, NOTA_FA, NOTA_SOL, PAUZA};

void loop() {
  // fiecare nota tine 400 ms
  for (float nota : MELODIE) {
    pas = nota * FAZA_O_PERIOADA / PUNCTE_PE_SECUNDA;
    delay(400);
    pas = 0;  // o mica pauza, ca sa se auda separat doua note la fel
    delay(40);
  }
}
