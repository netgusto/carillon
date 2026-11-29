// TEST ONLY: fire solenoids for exact times on command over USB.
//   s <note 0..12> <microseconds>                one bell
//   m <bitmask 13 bits> <microseconds>           several bells, same pulse
//   p <note> <us> [<note> <us> ...]              several bells together, each its own pulse
// Pulses are capped at 30 ms. Replies "ok ..." with the board time of the strike.
#include <Arduino.h>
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

// Fire every bell in 'bits' at once; bell i is released after us[i] microseconds.
void fire(uint16_t bits, const long *us) {
  unsigned long t0 = micros();
  uint16_t on = bits;
  writeBits(on);
  while (on) {
    unsigned long el = micros() - t0;
    uint16_t next = on;
    for (int i = 0; i < 13; i++)
      if ((on >> i & 1) && (long)el >= us[i]) next &= ~(1 << i);
    if (next != on) { on = next; writeBits(on); }
  }
}

void setup() {
  int pins[] = { SN1_DATA, SN1_CLOCK, SN1_LATCH, SN2_DATA, SN2_CLOCK, SN2_LATCH };
  for (int p : pins) pinMode(p, OUTPUT);
  writeBits(0);
  Serial.setTxTimeoutMs(0);
  Serial.begin(115200);
  Serial.setTimeout(50);
  Serial.println("STRIKETEST ready");
}

void loop() {
  if (!Serial.available()) return;
  String line = Serial.readStringUntil('\n');
  line.trim();
  char cmd = line.length() ? line[0] : 0;
  long vals[32]; int n = 0;
  const char *p = line.c_str() + 1;
  char *end;
  while (n < 32) {
    long v = strtol(p, &end, 10);
    if (end == p) break;
    vals[n++] = v; p = end;
  }
  long us[13] = { 0 }; uint16_t bits = 0; bool ok = true;
  if ((cmd == 's' || cmd == 'm') && n == 2) {
    if (vals[1] <= 0 || vals[1] > 30000) ok = false;
    if (cmd == 's') { if (vals[0] < 0 || vals[0] > 12) ok = false; else bits = 1 << vals[0]; }
    else bits = vals[0] & 0x1FFF;
    for (int i = 0; i < 13; i++) us[i] = vals[1];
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
