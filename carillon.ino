#include <Arduino.h>
#include <vector>
#include <algorithm>

// Papa vous aime Cherie Martin Sylvestre Ulysse!

struct Score;

// ---------------------------------------------------------------------
// 1) NOTE ENUM & HELPERS
// ---------------------------------------------------------------------
enum Note {
  C4, CS4, D4, DS4, E4, F4, FS4, G4,
  GS4, _A4, AS4, B4, C5, Rest,
  // Volume markers, not notes: {Light, 0}, {Soft, 0} or {Loud, 0} anywhere in a voice changes
  // the level of every strike from that moment on (all voices), until the next marker.
  Light, Soft, Loud
};

int noteToNoteIndex(Note n) {
  switch (n) {
    case C4:  return 0;
    case CS4: return 1;
    case D4:  return 2;
    case DS4: return 3;
    case E4:  return 4;
    case F4:  return 5;
    case FS4: return 6;
    case G4:  return 7;
    case GS4: return 8;
    case _A4: return 9;
    case AS4: return 10;
    case B4:  return 11;
    case C5:  return 12;
    default:  return -1;  // For Rest or unrecognized
  }
}

// ---------------------------------------------------------------------
// 2) DATA STRUCTS
// ---------------------------------------------------------------------
struct NoteDuration {
  Note note;
  double duration;
};

struct Score {
  double eighth_note_duration_seconds;
  // melody[measureIndex][voiceIndex] => vector of NoteDuration
  std::vector<std::vector<std::vector<NoteDuration>>> melody;
};

struct Event {
  unsigned long time_us;   // when to start the pulse, in microseconds from the measure start
  uint8_t bell;            // 0..12
  uint8_t level;           // LIGHT_LEVEL, SOFT_LEVEL or LOUD_LEVEL
};

// ---------------------------------------------------------------------
// 3) GLOBALS FOR PLAYBACK
// ---------------------------------------------------------------------
std::vector<std::vector<Event>> measureEvents;  // measure -> strikes, in time order
std::vector<unsigned long> measureLengthUs;     // measure -> its length in microseconds
unsigned long measureStartTime_us = 0;
int currentMeasure = 0;
int currentEventIndex = 0;
bool playing = false;  // Will set to true when we load a new song

// Which notes (0..12) are currently ON
bool notesOn[13] = { false };

// ---------------------------------------------------------------------
// 4) SHIFT REGISTER PINS & HELPERS (adjust for your wiring)
// ---------------------------------------------------------------------
const int SN1_DATA  = 35;  // For notes 0..7
const int SN1_CLOCK = 36;
const int SN1_LATCH = 37;

const int SN2_DATA  = 38;  // For notes 8..12
const int SN2_CLOCK = 39;
const int SN2_LATCH = 40;

String byteToBinaryString(uint8_t b) {
  String s;
  for (int i = 7; i >= 0; i--) {
    s += (b & (1 << i)) ? '1' : '0';
  }
  return s;
}

void updateSolenoids() {
  // SN1 => notes 0..7
  uint8_t first_byte = 0;
  for (int i = 0; i < 8; i++) {
    if (i < 13 && notesOn[i]) {
      first_byte |= (1 << i);
    }
  }
  // SN2 => notes 8..12
  uint8_t second_byte = 0;
  for (int i = 8; i < 13; i++) {
    if (notesOn[i]) {
      second_byte |= (1 << (i - 8));
    }
  }

  // Send first_byte to SN1
  digitalWrite(SN1_LATCH, LOW);
  shiftOut(SN1_DATA, SN1_CLOCK, MSBFIRST, first_byte);
  digitalWrite(SN1_LATCH, HIGH);

  // Send second_byte to SN2
  digitalWrite(SN2_LATCH, LOW);
  shiftOut(SN2_DATA, SN2_CLOCK, MSBFIRST, second_byte);
  digitalWrite(SN2_LATCH, HIGH);

  // Debug (optional):
  // Serial.print("SN2 SN1: ");
  // Serial.print(byteToBinaryString(second_byte));
  // Serial.print(" ");
  // Serial.println(byteToBinaryString(first_byte));
}

void snLow(int data_pin, int clock_pin, int latch_pin) {
  digitalWrite(latch_pin, LOW);
  shiftOut(data_pin, clock_pin, MSBFIRST, 0x00);
  digitalWrite(latch_pin, HIGH);
}
void sn1Low() { snLow(SN1_DATA, SN1_CLOCK, SN1_LATCH); }
void sn2Low() { snLow(SN2_DATA, SN2_CLOCK, SN2_LATCH); }

// ---------------------------------------------------------------------
// 5) STRIKE CALIBRATION, ONE SET PER VOLUME LEVEL
// ---------------------------------------------------------------------
// Measured on 2026-11-29 with the solenoids on a 12 V supply, by recording every bell with
// a microphone. CALIBRATION.md has the method, the measurements and how to redo them.
// Everything here changes with the supply voltage, and with any solenoid or bell that moves
// or is replaced: recalibrate after any of those.
//
// A strike is one pulse on a solenoid. The striker reaches its bell about 11 to 12 ms after
// the pulse starts. A shorter pulse lets it coast the rest of the way; a longer one presses
// it against the bell and dulls the note. Below a threshold (7 to 9.5 ms) the bell does not ring.

enum Level { LIGHT_LEVEL = 0, SOFT_LEVEL = 1, LOUD_LEVEL = 2 };
const int LEVEL_COUNT = 3;

// The level every tune starts at. A score changes it from any point with {Light, 0},
// {Soft, 0} or {Loud, 0}.
const Level defaultLevel = LIGHT_LEVEL;

struct LevelCalibration {
  // Pulse for the bell struck alone, in microseconds.
  unsigned int pulseUs[13];
  // When the striker reaches the bell after its pulse starts, in microseconds after the
  // fastest bell (any level). Only the differences matter: they are used to start each
  // pulse a little later or earlier so that the strikes land together and on the beat.
  unsigned int impactUs[13];
  // Solenoids that are on at the same time share the supply and pull more weakly, more than
  // in proportion as more come on. With k extra solenoids on, each pulse lasts
  //   1 + chordStretch * k + chordStretch2 * k * k
  // times as long (0.25, 0 = +25% per extra solenoid), worked out continuously while they
  // overlap, so it also covers chords that were never measured.
  float chordStretch;
  float chordStretch2;
  // They also land at a different time: microseconds later (negative: earlier) per extra bell
  // struck together. Later when the supply sags; earlier at the light level, where the
  // lengthened pulse gives a striker more push than its barely-ringing solo pulse.
  int chordLagUs;
  // No pulse lasts longer than this, however many solenoids are on: past it the striker
  // only presses on the bell.
  unsigned int maxPulseUs;
};

const LevelCalibration calibration[LEVEL_COUNT] = {
  // LIGHT: the lightest strike that still rings every time. Per bell, the lowest pulse that
  // rang on all 8 strikes in a sweep in 0.25 ms steps, and on every longer pulse (the higher
  // of two sweeps). F#4 and G#4 were measured again with 12 strikes per step after playing
  // tunes (F#4 too loud at 11.25 ms, G#4 thin or silent at 7 ms): thresholds drift both ways,
  // so both sit 0.25 to 0.5 ms above the last pulse that rang every time (F#4 9.25, G#4 7.75).
  { //  C4    C#4     D4    D#4     E4     F4    F#4     G4    G#4     A4    A#4     B4     C5
    {  7000,  8000,  8500,  7500,  7500,  7000,  9750,  8000,  8000,  7000,  9000,  9500,  8500 },
    {  5100,  4900,  3400,  4300,  5200,  2400,  2400,  4900,  5200,  5000,  4000,  6100,  4900 },
    0.09f, 0.06f, 300, 18000 },
  // SOFT: a gentle strike that still gives a clear note every time. Per bell, the shortest
  // pulse that rang on every strike, at least 1.5 ms past its threshold and within about
  // 6 dB of its full tone.
  { //  C4    C#4     D4    D#4     E4     F4    F#4     G4    G#4     A4    A#4     B4     C5
    {  9500, 10000, 10000,  9500,  9000,  9000, 12000, 10000,  9000,  9000, 10500, 11500, 10500 },
    {  1400,  2000,  2500,  1900,  2000,   800,  2000,  2000,  1100,  1800,  2800,  3700,  2600 },
    0.25f, 0.0f, 1000, 18000 },
  // LOUD: the loudest strike that still rings cleanly. Per bell, the shortest pulse within
  // 0.5 dB of its loudest, one step back where the next step dulls the note.
  { //  C4    C#4     D4    D#4     E4     F4    F#4     G4    G#4     A4    A#4     B4     C5
    { 12000, 13000, 13000, 13000, 12000, 12000, 13000, 13000, 12000, 12000, 13000, 14000, 13000 },
    {   700,   900,  1700,   900,   700,     0,  1600,   900,     0,   700,  1700,  3100,  2600 },
    0.12f, 0.0f, 1400, 18000 },
};
// C#4 and G4 were not wired when this was measured: their values are placeholders (a pulse
// between their neighbours', the median travel time of the level). Measure them once fixed.

// Chords up to this many bells land exactly together; larger ones as close as they can.
const int ALIGN_MAX_CHORD = 4;
// Strikes whose notes start within this many microseconds count as one chord.
const unsigned long CHORD_WINDOW_US = 2000;

// State of each solenoid while it is on.
double pulseRemainingUs[13] = { 0 };   // pulse still owed, in microseconds of driving alone
unsigned long pulseStartUs[13] = { 0 };
uint8_t coilLevel[13] = { 0 };
unsigned long lastPulseServiceUs = 0;

// Energise a solenoid for its calibrated pulse. Returns true if the outputs changed.
bool strikeNote(int bell, uint8_t level, unsigned long nowUs) {
  if (notesOn[bell]) {
    return false;  // this bell is already being struck (same note in two voices)
  }
  pulseRemainingUs[bell] = (double)calibration[level].pulseUs[bell];
  pulseStartUs[bell] = nowUs;
  coilLevel[bell] = level;
  notesOn[bell] = true;
  return true;
}

// Spend the time elapsed since the previous call and switch off the solenoids whose pulse is
// done. While several are on together, time counts for less for each of them (divided by
// 1 + chordStretch * k + chordStretch2 * k * k, k extra solenoids on), so every one is
// lengthened, and only for as long as they really overlap. Called on every pass of loop(), playing or not.
// Returns true if the outputs changed.
bool servicePulses(unsigned long nowUs) {
  unsigned long elapsedUs = nowUs - lastPulseServiceUs;
  lastPulseServiceUs = nowUs;

  int onCount = 0;
  for (int i = 0; i < 13; i++) {
    if (notesOn[i]) {
      onCount++;
    }
  }
  if (onCount == 0) {
    return false;
  }

  bool changed = false;
  for (int i = 0; i < 13; i++) {
    if (notesOn[i]) {
      const LevelCalibration &c = calibration[coilLevel[i]];
      int k = onCount - 1;
      pulseRemainingUs[i] -= (double)elapsedUs / (1.0 + c.chordStretch * k + c.chordStretch2 * k * k);
      if (pulseRemainingUs[i] <= 0 || nowUs - pulseStartUs[i] >= c.maxPulseUs) {
        notesOn[i] = false;
        changed = true;
      }
    }
  }
  return changed;
}

// ---------------------------------------------------------------------
// HELPER: Build measureEvents from a Score
// ---------------------------------------------------------------------
void buildEventsFromScore(const Score &sn) {
  measureEvents.clear();
  measureLengthUs.clear();

  // Every strike is started this long, minus its own travel time, after its note time,
  // so that the strikers land together. A constant delay of a few ms on the whole tune.
  unsigned long leadUs = 0;
  for (int lv = 0; lv < LEVEL_COUNT; lv++) {
    for (int b = 0; b < 13; b++) {
      long alone = calibration[lv].impactUs[b];
      long chord = alone + (long)calibration[lv].chordLagUs * (ALIGN_MAX_CHORD - 1);
      long t = alone > chord ? alone : chord;
      if (t > (long)leadUs) {
        leadUs = (unsigned long)t;
      }
    }
  }

  struct Mark { unsigned long t; uint8_t level; };
  struct Strike { unsigned long t; uint8_t bell; };
  uint8_t level = defaultLevel;  // carried from measure to measure

  for (size_t measureIndex = 0; measureIndex < sn.melody.size(); measureIndex++) {
    auto &measure = sn.melody[measureIndex];
    std::vector<Mark> marks;
    std::vector<Strike> strikes;
    unsigned long lengthUs = 0;

    // Note times of every voice; the measure lasts as long as its longest voice
    for (auto &voice : measure) {
      unsigned long t = 0;
      for (auto &nd : voice) {
        if (nd.note == Light || nd.note == Soft || nd.note == Loud) {
          marks.push_back({ t, (uint8_t)(nd.note == Loud ? LOUD_LEVEL : nd.note == Soft ? SOFT_LEVEL : LIGHT_LEVEL) });
        } else {
          int bell = noteToNoteIndex(nd.note);
          if (bell >= 0 && bell < 13) {
            strikes.push_back({ t, (uint8_t)bell });
          }
        }
        t += (unsigned long)(nd.duration * sn.eighth_note_duration_seconds * 1e6);
      }
      if (t > lengthUs) {
        lengthUs = t;
      }
    }
    std::stable_sort(marks.begin(), marks.end(), [](const Mark &a, const Mark &b) { return a.t < b.t; });
    std::stable_sort(strikes.begin(), strikes.end(), [](const Strike &a, const Strike &b) { return a.t < b.t; });

    std::vector<Event> events;
    size_t m = 0;
    for (size_t i = 0; i < strikes.size(); i++) {
      // The level in force at this note (a marker at the same moment already applies)
      while (m < marks.size() && marks[m].t <= strikes[i].t) {
        level = marks[m++].level;
      }
      // How many bells are struck together with this one
      int chord = 0;
      for (auto &o : strikes) {
        unsigned long d = o.t > strikes[i].t ? o.t - strikes[i].t : strikes[i].t - o.t;
        if (d <= CHORD_WINDOW_US) {
          chord++;
        }
      }
      const LevelCalibration &c = calibration[level];
      long travelUs = (long)c.impactUs[strikes[i].bell] + (long)c.chordLagUs * (chord - 1);
      long startUs = (long)strikes[i].t + (long)leadUs - travelUs;
      events.push_back({ (unsigned long)(startUs > 0 ? startUs : 0), strikes[i].bell, level });
    }
    while (m < marks.size()) {
      level = marks[m++].level;  // markers after the last strike of the measure
    }

    std::stable_sort(events.begin(), events.end(), [](const Event &a, const Event &b) { return a.time_us < b.time_us; });
    measureEvents.push_back(events);
    measureLengthUs.push_back(lengthUs);
  }
}

// ---------------------------------------------------------------------
// HELPER: Start playing a given score from scratch
// ---------------------------------------------------------------------
void playScore(const Score &score) {
  // Turn off any currently playing notes
  for (int i = 0; i < 13; i++) {
    notesOn[i] = false;
    pulseRemainingUs[i] = 0;
  }
  updateSolenoids();

  // Build the measureEvents from this Score
  buildEventsFromScore(score);

  // Set up for playback
  if (!measureEvents.empty()) {
    measureStartTime_us = micros();
    currentMeasure = 0;
    currentEventIndex = 0;
    playing = true;
    Serial.println("Starting playback of the next score.");
  } else {
    playing = false;
    Serial.println("No measures found in the chosen score. Nothing to play.");
  }
}

// ---------------------------------------------------------------------
// HELPER: The playlist. To add a song: one more case below, and SCORE_COUNT + 1.
// ---------------------------------------------------------------------
const int SCORE_COUNT = 36;

Score scoreByIndex(int r) {
  switch (r) {
    case 0: return silent_night();
    case 1: return casse_noisette();
    case 2: return last_christmas();
    case 3: return somewhere_in_my_memory();
    case 4: return vive_le_vent();
    case 5: return we_wish();
    case 6: return rocking_around();
    case 7: return petit_papa_noel();
    case 8: return carol_of_the_bells();
    case 9: return edwigs_theme();
    case 10: return deck_the_halls();
    case 11: return feliz_navidad();
    case 12: return canon_de_noel();
    case 13: return mon_beau_sapin();
    case 14: return joy_to_the_world();
    case 15: return let_it_snow();
    case 16: return white_christmas();
    case 17: return kling_glockchen();
    case 18: return leise_rieselt();
    case 19: return il_est_ne();
    case 20: return les_anges();
    case 21: return minuit_chretiens();
    case 22: return entre_le_boeuf();
    case 23: return alle_jahre_wieder();
    case 24: return ihr_kinderlein_kommet();
    case 25: return o_du_froehliche();
    case 26: return morgen_kommt_der_weihnachtsmann();
    case 27: return lasst_uns_froh();
    case 28: return rudolph();
    case 29: return jingle_bell_rock();
    case 30: return santa_claus_is_coming();
    case 31: return nutcracker_march();
    case 32: return frosty_the_snowman();
    case 33: return suesser_die_glocken();
    case 34: return vois_sur_ton_chemin();
    case 35: return nutcracker_reed_flutes();
    default: return somewhere_in_my_memory();
  }
}

// ---------------------------------------------------------------------
// HELPER: Pick the next Score. The playlist is shuffled like a deck of cards:
// every song plays once before any comes back, then the deck is shuffled again.
// (The deck is not kept across power cuts: each boot starts a fresh shuffle.)
// ---------------------------------------------------------------------
int playOrder[SCORE_COUNT];
int playPosition = SCORE_COUNT;  // deck used up => shuffle before the first song
int lastPlayedIndex = -1;

int nextScoreIndex() {
  if (playPosition >= SCORE_COUNT) {
    for (int i = 0; i < SCORE_COUNT; i++) {
      playOrder[i] = i;
    }
    // Fisher-Yates shuffle. randomSeed() is called in setup so it differs each boot.
    for (int i = SCORE_COUNT - 1; i > 0; i--) {
      int j = random(i + 1);
      int tmp = playOrder[i];
      playOrder[i] = playOrder[j];
      playOrder[j] = tmp;
    }
    // Don't open the new deck with the song that closed the previous one
    if (SCORE_COUNT > 1 && playOrder[0] == lastPlayedIndex) {
      int j = 1 + random(SCORE_COUNT - 1);
      int tmp = playOrder[0];
      playOrder[0] = playOrder[j];
      playOrder[j] = tmp;
    }
    playPosition = 0;
  }
  lastPlayedIndex = playOrder[playPosition++];
  return lastPlayedIndex;
}

Score pickRandomScore() {
//  return casse_noisette();
  return scoreByIndex(nextScoreIndex());
}

// ---------------------------------------------------------------------
// TIMING FOR RANDOM PLAYBACK
// ---------------------------------------------------------------------
unsigned long nextSongMillis = 2000;  // Start first playback at 2s after boot

// (5 minutes in milliseconds)
const unsigned long songInterval = 5UL * 60UL * 1000UL; 

// ---------------------------------------------------------------------
// 7) SETUP
// ---------------------------------------------------------------------
void setup() {

  // Use ESP32 hardware RNG for an initial seed
  randomSeed(esp_random());

  pinMode(SN1_DATA,  OUTPUT);
  pinMode(SN1_CLOCK, OUTPUT);
  pinMode(SN1_LATCH, OUTPUT);

  pinMode(SN2_DATA,  OUTPUT);
  pinMode(SN2_CLOCK, OUTPUT);
  pinMode(SN2_LATCH, OUTPUT);

  sn1Low();
  sn2Low();

  // Watchdog: if loop() ever stops running (for about 5 seconds), the board resets
  // and the lines above release every solenoid. Without it a hang during a pulse
  // would leave a coil energised until the power is cut.
  enableLoopWDT();

  // We're not starting to play immediately; we wait for nextSongMillis
  playing = false;

//  Serial.begin(115200);

  // Wait for Serial to initialize (especially important on some boards)
//  while (!Serial) { }
}

// ---------------------------------------------------------------------
// 8) MAIN LOOP
// ---------------------------------------------------------------------
void loop() {
  unsigned long nowMs = millis();

  // If we're not currently playing and it's time for the next song
  // (compared as a difference so it keeps working when millis() wraps after 49 days):
  if (!playing && (long)(nowMs - nextSongMillis) >= 0) {
    // Pick the next score of the shuffled playlist and play it
    Score rnd = pickRandomScore();
    playScore(rnd);

    // Schedule the next song 5 minutes from now
    nextSongMillis = nowMs + songInterval;
  }

  unsigned long nowUs = micros();

  // End the pulses that are done. This runs on every pass, playing or not,
  // so a solenoid is never left energised.
  bool outputsChanged = servicePulses(nowUs);

  // If we are playing, start the strikes that are due and move from measure to measure
  if (playing) {
    auto &events = measureEvents[currentMeasure];
    unsigned long inMeasureUs = nowUs - measureStartTime_us;

    while (currentEventIndex < (int)events.size() && inMeasureUs >= events[currentEventIndex].time_us) {
      Event &e = events[currentEventIndex];
      if (strikeNote(e.bell, e.level, nowUs)) {
        outputsChanged = true;
      }
      currentEventIndex++;
    }

    // The next measure starts exactly where this one ends, so no lateness accumulates
    if (currentEventIndex >= (int)events.size() && inMeasureUs >= measureLengthUs[currentMeasure]) {
      measureStartTime_us += measureLengthUs[currentMeasure];
      currentMeasure++;
      currentEventIndex = 0;
      if (currentMeasure >= (int)measureEvents.size()) {
        playing = false;
        Serial.println("All measures played for this score. Waiting for next interval...");
      }
    }
  }

  // One update of the shift registers per pass, with every change of this pass in it
  if (outputsChanged) {
    updateSolenoids();
  }
}
