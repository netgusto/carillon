// TEST ONLY: wiring check. Holds the solenoid outputs in BELLS on for ON_MS, then off for
// OFF_MS, over and over, so their signal can be followed with a multimeter (74HC595 pin,
// driver input, driver outputs, screw terminal, solenoid). Put a bell that works next to the
// one being checked, to compare the two at each point.
//
// Bells: 0 C4, 1 C#4, 2 D4, 3 D#4, 4 E4, 5 F4, 6 F#4, 7 G4, 8 G#4, 9 A4, 10 A#4, 11 B4, 12 C5.
// Bells 0..7 are SN1 outputs QA..QH (QA is pin 15, QB..QH are pins 1..7 of a 74HC595);
// bells 8..12 are SN2 QA..QE.
//
// With the 12 V solenoid supply connected, a held solenoid draws about 20 W and heats up:
// the test stops by itself after RUN_MINUTES. Check logic levels with the 12 V disconnected.
// Press reset (or unplug and replug) to run it again.

#include <Arduino.h>

const int BELLS[] = { 7, 0 };         // G4 (SN1 QH, pin 7, does not ring) and C4 (SN1 QA, pin 15, works)
const unsigned long ON_MS = 500;
const unsigned long OFF_MS = 1500;
const unsigned long RUN_MINUTES = 5;

const int SN1_DATA = 35, SN1_CLOCK = 36, SN1_LATCH = 37;
const int SN2_DATA = 38, SN2_CLOCK = 39, SN2_LATCH = 40;

void writeBits(uint16_t bits) {
  digitalWrite(SN1_LATCH, LOW);
  shiftOut(SN1_DATA, SN1_CLOCK, MSBFIRST, bits & 0xFF);
  digitalWrite(SN1_LATCH, HIGH);
  digitalWrite(SN2_LATCH, LOW);
  shiftOut(SN2_DATA, SN2_CLOCK, MSBFIRST, (bits >> 8) & 0x1F);
  digitalWrite(SN2_LATCH, HIGH);
}

void setup() {
  int pins[] = { SN1_DATA, SN1_CLOCK, SN1_LATCH, SN2_DATA, SN2_CLOCK, SN2_LATCH };
  for (int p : pins) pinMode(p, OUTPUT);
  writeBits(0);
  Serial.setTxTimeoutMs(5);  // not 0: on core 2.0.17 a 0 timeout blocks writes for weeks once nobody reads the port, with any solenoid that is on left on
  Serial.begin(115200);
}

void loop() {
  static unsigned long cycle = 0;
  if (millis() > RUN_MINUTES * 60000UL) {
    writeBits(0);
    static bool said = false;
    if (!said) { Serial.println("done: all outputs off (reset to run again)"); said = true; }
    delay(100);
    return;
  }
  cycle++;
  uint16_t bits = 0;
  for (int b : BELLS) bits |= 1 << b;
  writeBits(bits);
  Serial.printf("cycle %lu: outputs 0x%04x ON for %lu ms\n", cycle, bits, ON_MS);
  delay(ON_MS);
  writeBits(0);
  Serial.printf("cycle %lu: off for %lu ms\n", cycle, OFF_MS);
  delay(OFF_MS);
}
