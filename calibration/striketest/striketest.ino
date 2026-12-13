// TEST ONLY: fire solenoids for exact times on command over USB.
//   s <note 0..12> <microseconds>                one bell
//   m <bitmask 13 bits> <microseconds>           several bells, same pulse
//   p <note> <us> [<note> <us> ...]              several bells together, each its own pulse
//   h <note> <ms>                                hold one output high, for wiring checks
//   z                                            every output low
// Pulses are capped at 30 ms. Replies "ok ..." with the board time of the strike.
// Holds are capped at 5 s and end by themselves. A held solenoid on 12 V draws about 20 W:
// check logic levels with the solenoid supply disconnected, and keep holds short with it on.
#include <Arduino.h>
// One ESP32 pin per bell, wired to the xIN2 input of its driver, as in carillon.ino.
//                         C4 C#4 D4 D#4  E4  F4 F#4 G4 G#4 A4 A#4  B4  C5
const int NOTE_PINS[13] = {  4,  5, 6,  7, 13, 16, 17, 8, 42, 9, 10, 11, 12 };
// STBY of every driver module, high = awake; a 10 k resistor to ground holds it low until
// setup() has set every driver input low.
const int DRIVERS_AWAKE_PIN = 41;

void writeBits(uint16_t bits) {
  for (int i = 0; i < 13; i++) digitalWrite(NOTE_PINS[i], bits >> i & 1);
}

// Fire every bell in 'bits' at once; bell i is released after us[i] microseconds.
void fire(uint16_t bits, const long *us) {
  unsigned long t0 = micros();
  uint16_t on = bits;
  writeBits(on);
  while (on) {
    unsigned long el = micros() - t0;
    uint16_t next = on;
    for (int i = 0; i < 16; i++)
      if ((on >> i & 1) && (long)el >= us[i]) next &= ~(1 << i);
    if (next != on) { on = next; writeBits(on); }
  }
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
  Serial.setTimeout(50);
  Serial.println("STRIKETEST ready");
}

void loop() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  char cmd = line.length() ? line[0] : 0;
  if (cmd == 'z') {
    writeBits(0);
    Serial.println("ok z");
    return;
  }
  if (cmd == 'h') {
    long b = -1, ms = 0;
    if (sscanf(line.c_str() + 1, "%ld %ld", &b, &ms) != 2 || b < 0 || b > 12 || ms <= 0 || ms > 5000) {
      Serial.println("err");
      return;
    }
    writeBits(1 << b);
    Serial.printf("ok h %ld %ld holding\n", b, ms);
    delay(ms);
    writeBits(0);
    Serial.printf("ok h %ld released\n", b);
    return;
  }
  long vals[32]; int n = 0;
  const char *p = line.c_str() + 1;
  char *end;
  while (n < 32) {
    long v = strtol(p, &end, 10);
    if (end == p) break;
    vals[n++] = v; p = end;
  }
  long us[16] = { 0 }; uint16_t bits = 0; bool ok = true;
  if ((cmd == 's' || cmd == 'm') && n == 2) {
    if (vals[1] <= 0 || vals[1] > 30000) ok = false;
    if (cmd == 's') { if (vals[0] < 0 || vals[0] > 12) ok = false; else bits = 1 << vals[0]; }
    else bits = vals[0] & 0x1FFF;
    for (int i = 0; i < 16; i++) us[i] = vals[1];
  } else if (cmd == 'p' && n >= 2 && n % 2 == 0) {
    for (int k = 0; k < n; k += 2) {
      long b = vals[k], u = vals[k + 1];
      if (b < 0 || b > 12 || u <= 0 || u > 30000) ok = false;
      else { bits |= 1 << b; us[b] = u; }
    }
  } else ok = false;
  if (!ok || !bits) { Serial.println("err"); return; }
  unsigned long t = micros();
  fire(bits, us);
  Serial.printf("ok %s %lu\n", line.c_str(), t);
}
