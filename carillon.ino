#include <Arduino.h>
#include <vector>
#include <algorithm>
// For the web control in web.ino (Arduino appends the other .ino files after this one, so
// their headers go here).
#include <WiFi.h>
#include <ESPmDNS.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <esp_http_server.h>
#include <esp_wifi.h>
#include "webpage.h"

// loop() times the strikes and must have core 1 to itself: WiFi, the web server and the WiFi
// event handler run on core 0 (web.ino). The event handler is on core 1 by default.
#if !defined(ARDUINO_RUNNING_CORE) || ARDUINO_RUNNING_CORE != 1 || !defined(ARDUINO_EVENT_RUNNING_CORE) || ARDUINO_EVENT_RUNNING_CORE != 0
#error "Build with WiFi events on core 0: arduino-cli compile --fqbn esp32:esp32:esp32s3:EventsCore=0 . (Arduino IDE: Tools > Events Run On: Core 0). See README."
#endif

// Papa vous aime Cherie Martin Sylvestre Ulysse!

struct Score;

// A request from the web page to loop(), see section 6. Declared up here, before the first
// function, because that is where Arduino puts the function prototypes it generates.
enum CommandType : uint8_t { CMD_PLAY, CMD_STOP, CMD_NEXT, CMD_AUTO, CMD_INTERVAL, CMD_LEVEL, CMD_SCALE, CMD_BELL, CMD_LIGHT_BOOST, CMD_TRIM };
struct Command {
  CommandType type;
  int32_t value;
};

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
// 4) SOLENOID DRIVER PINS (adjust for your wiring)
// ---------------------------------------------------------------------
// One ESP32 pin per note, wired to the xIN2 input of its driver (circuit.md has the table).
// Pins with no role at boot, no pull-up at reset and no high pulse at power-up (ESP32-S3
// datasheet v2.2, tables 2-1 and 2-2).
// E4 was on GPIO 15 until 2026-12-06, when that pin stopped driving its bell.
// C4 was on GPIO 4 until 2026-12-15. On the ESP32 board fitted on 2026-12-13 that pin is
// damaged (stuck high): driving it low makes the board restart in a loop, so it must never
// be an output on that board. Nothing may be wired to it either.
//                         C4 C#4 D4 D#4  E4  F4 F#4 G4 G#4 A4 A#4  B4  C5
const int NOTE_PINS[13] = { 14,  5, 6,  7, 13, 16, 17, 8, 42, 9, 10, 11, 12 };

// STBY of every driver module, high = awake. A 10 k resistor to ground holds the line low, so
// the drivers sleep (outputs off whatever their inputs do) from power-on, during a reset and
// while flashing. Raised in setup() once every driver input is low. A driver that is awake
// while its inputs float can hold its solenoid on: that burned a module on 2026-12-06.
const int DRIVERS_AWAKE_PIN = 41;

void updateSolenoids() {
  for (int i = 0; i < 13; i++) {
    digitalWrite(NOTE_PINS[i], notesOn[i] ? HIGH : LOW);
  }
}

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

// The level every tune starts at: light unless changed on the web page (kept across power
// cuts). A score changes it from any point with {Light, 0}, {Soft, 0} or {Loud, 0}.
uint8_t defaultLevel = LIGHT_LEVEL;

// Added to every light strike (taken off when negative), chosen on the web page (kept across
// power cuts), one of LIGHT_OFFSETS_US. Light is calibrated at the very edge of ringing, and the
// edge moves (room temperature, the supply, a bell shifting a little, the wiring): a positive
// offset gives a bell that has gone quiet its note back, a negative one softens strikes that
// have become too strong, without recalibrating. Applies from the next strike.
const int LIGHT_OFFSETS_US[] = { -2000, -1500, -1000, -500, 0, 100, 200, 300, 400, 500, 1000, 1500, 2000 };
int lightBoostUs = 0;

bool isLightBoost(long us) {
  for (int b : LIGHT_OFFSETS_US) {
    if ((long)b == us) {
      return true;
    }
  }
  return false;
}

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
  // Changed by ear on 2026-12-05, with the light strength (lightBoostUs) at +0 to +0.5 ms:
  // F#4 too loud, down 1.5 ms; C4, the quietest bell, up 0.7 ms; C5, B4 and G4 up 0.5 ms; then
  // every bell down 0.2 ms; then D4, E4 and F4 up 0.3 ms; then C#4 down and F#4 up 0.2 ms;
  // then F4 up 0.1 ms.
  // Changed by ear again on 2026-12-06, after the rewiring (each bell on its own ESP32 pin, no
  // shift registers), with the per-bell buttons of the web page and the light strength at 0:
  // C4 -1.3, C#4 -1.2, D4 -1.3, D#4 -0.3, E4 -0.4, F4 -0.2, F#4 -0.7, G4 -0.3, G#4 -0.5,
  // A#4 -0.7, C5 -0.9 ms; A4 and B4 unchanged. Every bell that changed went down: the strikes
  // are stronger with the new wiring.
  // And on 2026-12-13, the same way, on the replacement ESP32 board and D1 driver module:
  // C4 -0.2, C#4 -0.1, D4 -0.2, D#4 -0.3, E4 -0.4, F4 -0.4, G4 -0.5, G#4 -0.4, A4 -0.3,
  // A#4 -0.1, B4 -0.6 ms; F#4 and C5 unchanged.
  { //  C4    C#4     D4    D#4     E4     F4    F#4     G4    G#4     A4    A#4     B4     C5
    {  6000,  6300,  7100,  6700,  6800,  6600,  7550,  7500,  6900,  6500,  8000,  9200,  7900 },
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

// Per-bell trim, set on the web page (Bell test) and kept across power cuts: tenths of a
// millisecond added to that bell's pulse at that level (negative: taken off). It corrects one
// bell by ear without touching the calibration table; to make a trim permanent, add it to
// pulseUs above and set it back to 0 on the page.
const int TRIM_MAX = 30;  // 3 ms either way
int8_t bellTrim[LEVEL_COUNT][13] = {};

// The pulse of a bell struck alone, with its trim and the light strength, in microseconds.
long soloPulseUs(int bell, uint8_t level) {
  long us = (long)calibration[level].pulseUs[bell] + 100L * bellTrim[level][bell] + (level == LIGHT_LEVEL ? lightBoostUs : 0);
  return us < 1000 ? 1000 : us;
}

// Energise a solenoid for its calibrated pulse. Returns true if the outputs changed.
bool strikeNote(int bell, uint8_t level, unsigned long nowUs) {
  if (notesOn[bell]) {
    return false;  // this bell is already being struck (same note in two voices)
  }
  pulseRemainingUs[bell] = (double)soloPulseUs(bell, level);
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
// HELPER: The playlist. To add a song: one more case below, its title in SCORE_TITLES,
// and SCORE_COUNT + 1.
// ---------------------------------------------------------------------
const int SCORE_COUNT = 35;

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
    case 15: return white_christmas();
    case 16: return kling_glockchen();
    case 17: return leise_rieselt();
    case 18: return il_est_ne();
    case 19: return les_anges();
    case 20: return minuit_chretiens();
    case 21: return entre_le_boeuf();
    case 22: return alle_jahre_wieder();
    case 23: return ihr_kinderlein_kommet();
    case 24: return o_du_froehliche();
    case 25: return morgen_kommt_der_weihnachtsmann();
    case 26: return lasst_uns_froh();
    case 27: return rudolph();
    case 28: return jingle_bell_rock();
    case 29: return santa_claus_is_coming();
    case 30: return nutcracker_march();
    case 31: return frosty_the_snowman();
    case 32: return suesser_die_glocken();
    case 33: return vois_sur_ton_chemin();
    case 34: return nutcracker_reed_flutes();
    default: return somewhere_in_my_memory();
  }
}

// Shown on the web page, in the same order as scoreByIndex().
const char *const SCORE_TITLES[] = {
  "Silent Night",
  "Casse-Noisette : la Fée Dragée",
  "Last Christmas",
  "Somewhere in My Memory",
  "Vive le vent",
  "We Wish You a Merry Christmas",
  "Rockin' Around the Christmas Tree",
  "Petit Papa Noël",
  "Carol of the Bells",
  "Hedwig's Theme",
  "Deck the Halls",
  "Feliz Navidad",
  "Canon de Noël",
  "Mon beau sapin",
  "Joy to the World",
  "White Christmas",
  "Kling, Glöckchen",
  "Leise rieselt der Schnee",
  "Il est né le divin enfant",
  "Les anges dans nos campagnes",
  "Minuit, chrétiens",
  "Entre le bœuf et l'âne gris",
  "Alle Jahre wieder",
  "Ihr Kinderlein, kommet",
  "O du fröhliche",
  "Morgen kommt der Weihnachtsmann",
  "Lasst uns froh und munter sein",
  "Rudolph the Red-Nosed Reindeer",
  "Jingle Bell Rock",
  "Santa Claus Is Coming to Town",
  "Casse-Noisette : Marche",
  "Frosty the Snowman",
  "Süßer die Glocken nie klingen",
  "Vois sur ton chemin",
  "Casse-Noisette : Danse des mirlitons",
};
static_assert(sizeof(SCORE_TITLES) / sizeof(SCORE_TITLES[0]) == SCORE_COUNT, "one title per tune in SCORE_TITLES");

// ---------------------------------------------------------------------
// HELPER: Bell test, from the web page: a chromatic scale up and down, or one bell at a time,
// to find a bell that does not ring. Neither counts as a tune played nor moves the schedule.
// ---------------------------------------------------------------------
const int TEST_SCALE = SCORE_COUNT;        // currentTune while the scale plays
const unsigned long SCALE_STEP_MS = 500;   // one bell every half second
uint32_t scaleDurationMs = 0;

Score chromaticScale(uint8_t level) {
  Score score;
  score.eighth_note_duration_seconds = SCALE_STEP_MS / 1000.0;  // one unit per bell
  std::vector<NoteDuration> voice;
  voice.push_back({ level == LOUD_LEVEL ? Loud : level == SOFT_LEVEL ? Soft : Light, 0 });
  for (int b = 0; b < 13; b++) {
    voice.push_back({ (Note)b, 1.0 });  // C4 .. C5
  }
  for (int b = 11; b >= 0; b--) {
    voice.push_back({ (Note)b, 1.0 });  // B4 .. C4
  }
  score.melody = { { voice } };
  return score;
}

// Length of every tune in milliseconds, worked out once at start-up with the same code that plays them.
uint32_t scoreDurationMs[SCORE_COUNT];

void measureScoreDurations() {
  for (int i = 0; i < SCORE_COUNT; i++) {
    buildEventsFromScore(scoreByIndex(i));
    unsigned long us = 0;
    for (unsigned long m : measureLengthUs) {
      us += m;
    }
    scoreDurationMs[i] = us / 1000;
  }
  buildEventsFromScore(chromaticScale(LIGHT_LEVEL));
  unsigned long us = 0;
  for (unsigned long m : measureLengthUs) {
    us += m;
  }
  scaleDurationMs = us / 1000;
  measureEvents.clear();
  measureLengthUs.clear();
}

// ---------------------------------------------------------------------
// HELPER: The next tune. The playlist is shuffled like a deck of cards: every song plays once
// before any comes back, then the deck is shuffled again. A tune picked on the web page counts
// as played in the current round. (The deck is not kept across power cuts: each boot starts a
// fresh shuffle.)
// ---------------------------------------------------------------------
int playOrder[SCORE_COUNT];
int playPosition = 0;  // playOrder[playPosition] is the next tune
int lastPlayedIndex = -1;

void shuffleDeck() {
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

// Count a tune as played in this round. It leaves the tunes still to come, which keep their
// order. When the round is over the next one is shuffled at once, so the next tune is always known.
void markPlayed(int tune) {
  for (int j = playPosition; j < SCORE_COUNT; j++) {
    if (playOrder[j] == tune) {
      for (int k = j; k > playPosition; k--) {
        playOrder[k] = playOrder[k - 1];
      }
      playOrder[playPosition++] = tune;
      break;
    }
  }
  lastPlayedIndex = tune;
  if (playPosition >= SCORE_COUNT) {
    shuffleDeck();
  }
}

// ---------------------------------------------------------------------
// 6) SCHEDULE, SETTINGS AND THE LINK WITH THE WEB PAGE
// ---------------------------------------------------------------------
// Settings changed on the web page, kept in the "carillon" namespace of the nvs partition.
bool autoPlay = true;                                // play a tune every songIntervalMs
unsigned long songIntervalMs = 5UL * 60UL * 1000UL;  // from the start of one tune to the start of the next
const unsigned long MIN_INTERVAL_MS = 60UL * 1000UL;
const unsigned long MAX_INTERVAL_MS = 60UL * 60UL * 1000UL;

unsigned long nextSongMillis = 0;      // when the next automatic tune starts
unsigned long scheduleFromMillis = 0;  // what the interval counts from: the last tune's start, or when auto play was turned on
int currentTune = -1;                  // the tune playing, -1 when silent
unsigned long tuneStartMillis = 0;
unsigned long playedCount = 0;         // since start-up

// How precisely the strikes are timed: the longest gap between two passes of loop() while a
// solenoid was on (a pulse can end that much late) and the latest a strike started, for the
// tune playing and for the last one that ended.
unsigned long tuneMaxGapUs = 0, tuneMaxLateUs = 0;
int lastTune = -1;
unsigned long lastGapUs = 0, lastLateUs = 0;
unsigned long worstGapUs = 0, worstLateUs = 0;  // over every tune since start-up
bool skipNextGap = false;  // the pass that builds a tune is slow, but every solenoid is off during it

Preferences prefs;
bool settingsDirty = false;
unsigned long settingsChangedMillis = 0;

void loadSettings() {
  prefs.begin("carillon", true);  // before the first save there is nothing to read: the defaults stay
  autoPlay = prefs.getBool("auto", autoPlay);
  songIntervalMs = prefs.getULong("interval", songIntervalMs);
  defaultLevel = prefs.getUChar("level", defaultLevel);
  // "lightoffset" (signed) replaced "lightboost" (unsigned, 0 or more) on 2026-12-06
  if (prefs.isKey("lightoffset")) {
    lightBoostUs = prefs.getInt("lightoffset", lightBoostUs);
  } else if (prefs.isKey("lightboost")) {
    lightBoostUs = (int)prefs.getUInt("lightboost", 0);
  }
  if (prefs.getBytesLength("trim") == sizeof bellTrim) {
    prefs.getBytes("trim", bellTrim, sizeof bellTrim);
  }
  prefs.end();
  songIntervalMs = constrain(songIntervalMs, MIN_INTERVAL_MS, MAX_INTERVAL_MS);
  if (defaultLevel >= LEVEL_COUNT) {
    defaultLevel = LIGHT_LEVEL;
  }
  if (!isLightBoost(lightBoostUs)) {
    lightBoostUs = 0;
  }
  for (int lv = 0; lv < LEVEL_COUNT; lv++) {
    for (int b = 0; b < 13; b++) {
      bellTrim[lv][b] = constrain(bellTrim[lv][b], -TRIM_MAX, TRIM_MAX);
    }
  }
}

// Writing to flash pauses both cores for a few milliseconds, which would lengthen a pulse:
// loop() saves only between tunes, with every solenoid off.
void saveSettings() {
  prefs.begin("carillon", false);
  prefs.putBool("auto", autoPlay);
  prefs.putULong("interval", songIntervalMs);
  prefs.putUChar("level", defaultLevel);
  prefs.putInt("lightoffset", lightBoostUs);
  prefs.putBytes("trim", bellTrim, sizeof bellTrim);
  prefs.end();
  settingsDirty = false;
}

// Requests from the web page (core 0) to loop() (core 1), which owns all the playback state.
// (CommandType and Command are declared at the top of the file.)
QueueHandle_t commandQueue = NULL;

bool sendCommand(CommandType type, int32_t value) {
  Command c = { type, value };
  return commandQueue != NULL && xQueueSend(commandQueue, &c, 0) == pdTRUE;
}

// What the web page shows. loop() copies it here whenever something changes; both sides hold
// statusMux while they read or write it.
struct PlayerStatus {
  int8_t tune;                // playing, -1 when silent
  bool idle;                  // no tune playing and every solenoid off
  bool autoPlay;
  uint8_t level;              // defaultLevel
  int16_t lightBoostUs;       // negative: taken off
  int8_t trim[LEVEL_COUNT][13];  // bellTrim
  uint32_t intervalMs;
  uint32_t tuneStartMs;       // millis() when the tune started
  uint32_t tuneDurationMs;
  uint32_t nextSongMs;        // millis() when the next automatic tune starts
  uint8_t deck[SCORE_COUNT];  // this round of the shuffle; deck[deckPos] is the next tune
  uint8_t deckPos;
  uint32_t playedCount;
  int8_t lastTune;            // the last tune that ended, and how precisely it was timed
  uint32_t lastGapUs, lastLateUs;
};
PlayerStatus sharedStatus;
portMUX_TYPE statusMux = portMUX_INITIALIZER_UNLOCKED;

// Set by the network task (web.ino) between tunes, while it does something that may read or
// write flash (which pauses both cores): no tune starts until it is cleared.
volatile bool holdPlayback = false;

bool anyCoilOn() {
  for (int i = 0; i < 13; i++) {
    if (notesOn[i]) {
      return true;
    }
  }
  return false;
}

void publishStatus() {
  PlayerStatus s;
  s.tune = currentTune;
  s.idle = !playing && !anyCoilOn();
  s.autoPlay = autoPlay;
  s.level = defaultLevel;
  s.lightBoostUs = lightBoostUs;
  memcpy(s.trim, bellTrim, sizeof s.trim);
  s.intervalMs = songIntervalMs;
  s.tuneStartMs = tuneStartMillis;
  s.tuneDurationMs = currentTune == TEST_SCALE ? scaleDurationMs : currentTune >= 0 ? scoreDurationMs[currentTune] : 0;
  s.nextSongMs = nextSongMillis;
  for (int i = 0; i < SCORE_COUNT; i++) {
    s.deck[i] = playOrder[i];
  }
  s.deckPos = playPosition;
  s.playedCount = playedCount;
  s.lastTune = lastTune;
  s.lastGapUs = lastGapUs;
  s.lastLateUs = lastLateUs;
  portENTER_CRITICAL(&statusMux);
  sharedStatus = s;
  portEXIT_CRITICAL(&statusMux);
}

// Start a tune now. The next automatic one follows songIntervalMs after this start.
void playTune(int tune) {
  if (tune < 0 || tune >= SCORE_COUNT) {
    return;
  }
  markPlayed(tune);
  playScore(scoreByIndex(tune));
  currentTune = playing ? tune : -1;
  tuneStartMillis = millis();
  scheduleFromMillis = tuneStartMillis;
  nextSongMillis = scheduleFromMillis + songIntervalMs;
  tuneMaxGapUs = 0;
  tuneMaxLateUs = 0;
  skipNextGap = true;
  playedCount++;
  publishStatus();
}

// Bell test: the chromatic scale, at the given level.
void playScale(uint8_t level) {
  if (level >= LEVEL_COUNT) {
    return;
  }
  playScore(chromaticScale(level));
  currentTune = playing ? TEST_SCALE : -1;
  tuneStartMillis = millis();
  tuneMaxGapUs = 0;
  tuneMaxLateUs = 0;
  skipNextGap = true;
  publishStatus();
}

// Bell test: one bell, struck by loop() in its next pass (like the strikes of a tune, so its
// pulse is timed the same way). Ignored while a tune plays.
int pendingBell = -1;
uint8_t pendingBellLevel = LIGHT_LEVEL;

// The tune is over or stopped. A pulse already started finishes by itself.
void endTune() {
  playing = false;
  if (currentTune >= 0) {
    lastTune = currentTune;
    lastGapUs = tuneMaxGapUs;
    lastLateUs = tuneMaxLateUs;
    worstGapUs = max(worstGapUs, tuneMaxGapUs);
    worstLateUs = max(worstLateUs, tuneMaxLateUs);
  }
  currentTune = -1;
  publishStatus();
}

void handleCommand(const Command &c) {
  unsigned long now = millis();
  switch (c.type) {
    case CMD_PLAY:
      if (!holdPlayback) {
        playTune(c.value);
      }
      break;
    case CMD_STOP:
      if (playing) {
        endTune();
      }
      break;
    case CMD_NEXT:
      if (!holdPlayback) {
        playTune(playOrder[playPosition]);
      }
      break;
    case CMD_AUTO:
      if (c.value && !autoPlay && !playing) {
        scheduleFromMillis = now;  // the first tune comes one interval after turning it on
      }
      autoPlay = c.value != 0;
      settingsDirty = true;
      break;
    case CMD_INTERVAL:
      songIntervalMs = constrain((unsigned long)c.value * 1000UL, MIN_INTERVAL_MS, MAX_INTERVAL_MS);
      settingsDirty = true;
      break;
    case CMD_LEVEL:
      if (c.value >= 0 && c.value < LEVEL_COUNT) {
        defaultLevel = c.value;  // from the next tune on
        settingsDirty = true;
      }
      break;
    case CMD_LIGHT_BOOST:
      if (isLightBoost(c.value)) {
        lightBoostUs = c.value;  // from the next strike on
        settingsDirty = true;
      }
      break;
    case CMD_TRIM: {  // value = bell + 16 * level + 256 * (trim + TRIM_MAX), or -1: every trim back to 0
      if (c.value == -1) {
        memset(bellTrim, 0, sizeof bellTrim);
        settingsDirty = true;
        break;
      }
      int bell = c.value % 16, level = c.value / 16 % 16, trim = c.value / 256 - TRIM_MAX;
      if (c.value >= 0 && bell < 13 && level < LEVEL_COUNT && trim >= -TRIM_MAX && trim <= TRIM_MAX) {
        bellTrim[level][bell] = trim;  // from the next strike on
        settingsDirty = true;
      }
      break;
    }
    case CMD_SCALE:
      if (!holdPlayback) {
        playScale(c.value);
      }
      break;
    case CMD_BELL:  // value = bell + 16 * level
      if (!playing && !holdPlayback && c.value % 16 < 13 && c.value / 16 < LEVEL_COUNT) {
        pendingBell = c.value % 16;
        pendingBellLevel = c.value / 16;
      }
      break;
  }
  if (c.type == CMD_AUTO || c.type == CMD_INTERVAL) {
    nextSongMillis = scheduleFromMillis + songIntervalMs;
    if ((long)(nextSongMillis - now) < 0) {
      nextSongMillis = now;  // a shorter interval that has already gone by: the next tune is due now
    }
  }
  if (settingsDirty) {
    settingsChangedMillis = now;
  }
  publishStatus();
}

// ---------------------------------------------------------------------
// 7) SETUP
// ---------------------------------------------------------------------
void setup() {

  // Use ESP32 hardware RNG for an initial seed
  randomSeed(esp_random());

  pinMode(DRIVERS_AWAKE_PIN, OUTPUT);
  digitalWrite(DRIVERS_AWAKE_PIN, LOW);
  for (int i = 0; i < 13; i++) {
    pinMode(NOTE_PINS[i], OUTPUT);
    digitalWrite(NOTE_PINS[i], LOW);
  }

  delay(5);                               // every driver input has been low for a moment
  digitalWrite(DRIVERS_AWAKE_PIN, HIGH);  // wake the drivers
  delay(5);                               // they need about a millisecond to wake up

  loadSettings();
  measureScoreDurations();
  shuffleDeck();
  commandQueue = xQueueCreate(16, sizeof(Command));
  playing = false;
  publishStatus();

  // WiFi and the web page, on core 0 (web.ino). Returns once WiFi has started: starting it
  // reads and writes flash, so it is done before the first tune.
  startNetwork();

  // Watchdog: if loop() ever stops running (for about 5 seconds), the board resets
  // and the lines above release every solenoid. Without it a hang during a pulse
  // would leave a coil energised until the power is cut.
  enableLoopWDT();

  // The first tune 2 s after start-up, if auto play is on
  scheduleFromMillis = millis();
  nextSongMillis = scheduleFromMillis + 2000;
  publishStatus();

//  Serial.begin(115200);
}

// ---------------------------------------------------------------------
// 8) MAIN LOOP
// ---------------------------------------------------------------------
unsigned long lastPassUs = 0;
bool coilsOnLastPass = false;

void loop() {
  // Requests from the web page
  Command command;
  while (xQueueReceive(commandQueue, &command, 0) == pdTRUE) {
    handleCommand(command);
  }

  unsigned long nowMs = millis();

  // Time for the next tune of the shuffled playlist (compared as a difference so it keeps
  // working when millis() wraps after 49 days)
  if (autoPlay && !playing && !holdPlayback && (long)(nowMs - nextSongMillis) >= 0) {
    playTune(playOrder[playPosition]);
  }

  unsigned long nowUs = micros();
  if (coilsOnLastPass && !skipNextGap && nowUs - lastPassUs > tuneMaxGapUs) {
    tuneMaxGapUs = nowUs - lastPassUs;
  }
  skipNextGap = false;

  // End the pulses that are done. This runs on every pass, playing or not,
  // so a solenoid is never left energised.
  bool outputsChanged = servicePulses(nowUs);

  // If we are playing, start the strikes that are due and move from measure to measure
  if (playing) {
    auto &events = measureEvents[currentMeasure];
    unsigned long inMeasureUs = nowUs - measureStartTime_us;

    while (currentEventIndex < (int)events.size() && inMeasureUs >= events[currentEventIndex].time_us) {
      Event &e = events[currentEventIndex];
      if (inMeasureUs - e.time_us > tuneMaxLateUs) {
        tuneMaxLateUs = inMeasureUs - e.time_us;
      }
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
        endTune();
      }
    }
  }

  // A bell struck from the bell test
  if (pendingBell >= 0) {
    if (!playing && strikeNote(pendingBell, pendingBellLevel, nowUs)) {
      outputsChanged = true;
    }
    pendingBell = -1;
  }

  // One update of the driver pins per pass, with every change of this pass in it
  if (outputsChanged) {
    updateSolenoids();
  }

  bool coilsOn = anyCoilOn();
  if ((!playing && !coilsOn) != sharedStatus.idle) {
    publishStatus();  // the network task waits for this before writing to flash
  }
  coilsOnLastPass = coilsOn;
  lastPassUs = nowUs;

  if (settingsDirty && !playing && !coilsOn && nowMs - settingsChangedMillis > 2000) {
    saveSettings();
  }
}
