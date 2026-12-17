// Exemplu: ce trimite encoderul cand il rotim
// Encoderul: CLK la D8, DT la D9, + la 5V, GND la GND

#include <Arduino.h>

const int PIN_ENCODER_CLK = 8;
const int PIN_ENCODER_DT = 9;

// ce am citit data trecuta; -1 ca prima citire sa fie scrisa oricum
int clkInainte = -1;
int dtInainte = -1;

void setup() {
  pinMode(PIN_ENCODER_CLK, INPUT_PULLUP);
  pinMode(PIN_ENCODER_DT, INPUT_PULLUP);  // contactele encoderului duc pinii la GND, ca butonul
  Serial.begin(115200);
}

void loop() {
  int clk = digitalRead(PIN_ENCODER_CLK);
  int dt = digitalRead(PIN_ENCODER_DT);

  if (clk != clkInainte || dt != dtInainte) {  // altfel ar curge mii de randuri la fel
    Serial.print("CLK=");
    Serial.print(clk);
    Serial.print("  DT=");
    Serial.println(dt);
    // tinem minte, ca sa vedem urmatoarea schimbare
    clkInainte = clk;
    dtInainte = dt;
  }
}
