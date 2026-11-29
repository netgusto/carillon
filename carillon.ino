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
  GS4, _A4, AS4, B4, C5, Rest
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
  unsigned long time_us;   // Microseconds from measure start
  bool turnOn;             // true => note ON, false => note OFF
  Note note;
  double duration_seconds; // for logging / debugging
  int measureIndex;
  int voiceIndex;
};

// ---------------------------------------------------------------------
// 3) GLOBALS FOR PLAYBACK
// ---------------------------------------------------------------------
std::vector<std::vector<Event>> measureEvents;  // measure -> events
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
// 5) PULSE TIMING CONFIG & CONCURRENCY
// ---------------------------------------------------------------------
const int basePulseMicrosec = 7900; // base pulse in microseconds
const int pulseDelta[13] = {
  -1500,  // C4
  -1100,  // C#4
  -150,   // D4
  -900,   // D#4
  -400,   // E4
  -600,   // F4
  1500,   // F#4
  1100,   // G4
  -900,   // G#4
  -200,   // A4
  1000,   // A#4
  1500,   // B4
     0    // C5
};

// Solenoids that are energised together share the supply and each pulls more weakly,
// so each needs a longer pulse: +30% per extra solenoid that is on at the same time.
const double concurrencyExtra = 0.3;

double concurrencyFactor(int concurrencyCount) {
  // concurrency=1 => factor=1.0, concurrency=2 => ~1.3, concurrency=3 => ~1.6, etc.
  return 1.0 + concurrencyExtra * (concurrencyCount - 1);
}

// Pulse still owed to each energised solenoid, in microseconds of driving alone.
double pulseRemainingUs[13] = { 0 };
unsigned long lastPulseServiceUs = 0;

// Energise a solenoid for its calibrated pulse. Returns true if the outputs changed.
bool strikeNote(int noteIdx) {
  if (notesOn[noteIdx]) {
    return false;  // this bell is already being struck (same note in two voices)
  }
  long pulseUs = basePulseMicrosec + pulseDelta[noteIdx];
  if (pulseUs < 0) {
    pulseUs = 0;
  }
  pulseRemainingUs[noteIdx] = (double)pulseUs;
  notesOn[noteIdx] = true;
  return true;
}

// Spend the time elapsed since the previous call and switch off the solenoids whose pulse is done.
// While several are on together, time counts for less (divided by concurrencyFactor), so every
// one of them is stretched, and only for as long as they really overlap.
// Called on every pass of loop(), playing or not. Returns true if the outputs changed.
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

  double spentUs = (double)elapsedUs / concurrencyFactor(onCount);
  bool changed = false;
  for (int i = 0; i < 13; i++) {
    if (notesOn[i]) {
      pulseRemainingUs[i] -= spentUs;
      if (pulseRemainingUs[i] <= 0) {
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
  measureEvents.clear();  // Clear any previous events

  // For each measure => build the strike events (pulses are ended by servicePulses)
  for (size_t measureIndex = 0; measureIndex < sn.melody.size(); measureIndex++) {
    auto &measure = sn.melody[measureIndex];
    std::vector<Event> events;

    // We do it per-voice here:
    for (size_t voiceIndex = 0; voiceIndex < measure.size(); voiceIndex++) {
      auto &voice = measure[voiceIndex];
      unsigned long currentTimeUs = 0; // reset at start of each voice

      for (auto &nd : voice) {
        double durationSecs = nd.duration * sn.eighth_note_duration_seconds;
        unsigned long noteDurationUs = (unsigned long)(durationSecs * 1e6);

        // If not Rest => schedule the strike
        if (nd.note != Rest) {
          int idx = noteToNoteIndex(nd.note);
          if (idx >= 0 && idx < 13) {
            // ON event
            Event onEv;
            onEv.time_us          = currentTimeUs;
            onEv.turnOn           = true;
            onEv.note             = nd.note;
            onEv.duration_seconds = durationSecs;
            onEv.measureIndex     = measureIndex;
            onEv.voiceIndex       = voiceIndex;
            events.push_back(onEv);
          }
        }

        // Dummy event for measure timing
        Event dummyEv;
        dummyEv.time_us          = currentTimeUs + noteDurationUs;
        dummyEv.turnOn           = false;
        dummyEv.note             = Rest;
        dummyEv.duration_seconds = durationSecs;
        dummyEv.measureIndex     = measureIndex;
        dummyEv.voiceIndex       = voiceIndex;
        events.push_back(dummyEv);

        currentTimeUs += noteDurationUs;
      }
    }

    // Sort events by time (stable: simultaneous events keep their voice order)
    std::stable_sort(events.begin(), events.end(), [](const Event &a, const Event &b) {
      return a.time_us < b.time_us;
    });

    measureEvents.push_back(events);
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

  // If we are playing, run the event logic:
  if (playing) {
    if (currentMeasure >= (int)measureEvents.size()) {
      // All measures are done
      playing = false;
      Serial.println("All measures played for this score. Waiting for next interval...");
    } else {
      auto &events = measureEvents[currentMeasure];

      // Process due events
      while (currentEventIndex < (int)events.size() &&
             (nowUs - measureStartTime_us) >= events[currentEventIndex].time_us) {

        Event &e = events[currentEventIndex];
        if (e.turnOn && e.note != Rest) {
          int noteIdx = noteToNoteIndex(e.note);
          if (noteIdx >= 0 && noteIdx < 13) {
            if (strikeNote(noteIdx)) {
              outputsChanged = true;
            }
          }
        }

        currentEventIndex++;
      }

      // If measure is done, move on
      if (currentEventIndex >= (int)events.size()) {
        // The next measure starts exactly where this one ends, so no lateness accumulates
        if (!events.empty()) {
          measureStartTime_us += events.back().time_us;
        }
        currentMeasure++;
        currentEventIndex = 0;
        if (currentMeasure >= (int)measureEvents.size()) {
          playing = false;
          Serial.println("All measures played for this score. Waiting for next interval...");
        }
      }
    }
  }

  // One update of the shift registers per pass, with every change of this pass in it
  if (outputsChanged) {
    updateSolenoids();
  }
}
