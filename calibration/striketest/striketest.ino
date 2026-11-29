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
const int SN1_DATA = 35, SN1_CLOCK = 36, SN1_LATCH = 37;
const int SN2_DATA = 38, SN2_CLOCK = 39, SN2_LATCH = 40;

void writeBits(uint16_t bits) {
  digitalWrite(SN1_LATCH, LOW);
  shiftOut(SN1_DATA, SN1_CLOCK, MSBFIRST, bits & 0xFF);
  digitalWrite(SN1_LATCH, HIGH);
  digitalWrite(SN2_LATCH, LOW);
  shiftOut(SN2_DATA, SN2_CLOCK, MSBFIRST, (bits >> 8) & 0xFF);  // QF..QH (13..15) are unused by the firmware
  digitalWrite(SN2_LATCH, HIGH);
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
  int pins[] = { SN1_DATA, SN1_CLOCK, SN1_LATCH, SN2_DATA, SN2_CLOCK, SN2_LATCH };
  for (int p : pins) pinMode(p, OUTPUT);
  writeBits(0);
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
    if (sscanf(line.c_str() + 1, "%ld %ld", &b, &ms) != 2 || b < 0 || b > 15 || ms <= 0 || ms > 5000) {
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
    if (cmd == 's') { if (vals[0] < 0 || vals[0] > 15) ok = false; else bits = 1 << vals[0]; }  // 13..15: unused SN2 outputs, for wiring checks
    else bits = vals[0] & 0xFFFF;
    for (int i = 0; i < 16; i++) us[i] = vals[1];
  } else if (cmd == 'p' && n >= 2 && n % 2 == 0) {
    for (int k = 0; k < n; k += 2) {
      long b = vals[k], u = vals[k + 1];
      if (b < 0 || b > 15 || u <= 0 || u > 30000) ok = false;
      else { bits |= 1 << b; us[b] = u; }
    }
  } else ok = false;
  if (!ok || !bits) { Serial.println("err"); return; }
  unsigned long t = micros();
  fire(bits, us);
  Serial.printf("ok %s %lu\n", line.c_str(), t);
}
