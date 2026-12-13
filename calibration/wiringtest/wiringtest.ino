// TEST ONLY: wiring check. Holds the solenoid outputs in BELLS on for ON_MS, then off for
// OFF_MS, over and over, so their signal can be followed with a multimeter (ESP32 pin,
// driver input, driver output, screw terminal, solenoid). Put a bell that works next to the
// one being checked, to compare the two at each point.
//
// Bells: 0 C4, 1 C#4, 2 D4, 3 D#4, 4 E4, 5 F4, 6 F#4, 7 G4, 8 G#4, 9 A4, 10 A#4, 11 B4, 12 C5.
//
// With the 12 V solenoid supply connected, a held solenoid draws about 20 W and heats up:
// the test stops by itself after RUN_MINUTES. Check logic levels with the 12 V disconnected.
// Press reset (or unplug and replug) to run it again.

#include <Arduino.h>

const int BELLS[] = { 7, 0 };         // the bell being checked and one that works
const unsigned long ON_MS = 500;
const unsigned long OFF_MS = 1500;
const unsigned long RUN_MINUTES = 5;

// One ESP32 pin per bell, wired to the xIN2 input of its driver, as in carillon.ino.
//                         C4 C#4 D4 D#4  E4  F4 F#4 G4 G#4 A4 A#4  B4  C5
const int NOTE_PINS[13] = {  4,  5, 6,  7, 13, 16, 17, 8, 42, 9, 10, 11, 12 };
// STBY of every driver module, high = awake; a 10 k resistor to ground holds it low until
// setup() has set every driver input low.
const int DRIVERS_AWAKE_PIN = 41;

void writeBits(uint16_t bits) {
  for (int i = 0; i < 13; i++) digitalWrite(NOTE_PINS[i], bits >> i & 1);
}

void setup() {
  pinMode(DRIVERS_AWAKE_PIN, OUTPUT);
  digitalWrite(DRIVERS_AWAKE_PIN, LOW);
  for (int p : NOTE_PINS) pinMode(p, OUTPUT);
  writeBits(0);
  delay(5);
  digitalWrite(DRIVERS_AWAKE_PIN, HIGH);  // every input is low: wake the drivers
  delay(5);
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
