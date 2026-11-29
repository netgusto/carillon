# Carillon

Thirteen tuned hand bells, each struck by its own solenoid. An ESP32-S3 plays one Christmas tune every five minutes from a playlist of 36.

The tunes can be listened to without the machine using the preview in [carillon-rust](https://github.com/netgusto/carillon-rust), which renders the same scores to a WAV file.

## Hardware

| Part | What is known |
|---|---|
| Bells | Fuzeau ref. 70610, 13 tuned bells, chromatic from C4 to C5 as named in the code. They sound two octaves higher than their names. |
| Strikers | 13 small push-pull solenoids, one per bell. |
| Controller | ESP32-S3. |
| Outputs | Two 8-bit shift registers, written with `shiftOut` (most significant bit first) and then latched. |
| Power | A USB power bank in the 2024 setup. |

Wiring, as the firmware expects it:

| Shift register | Data | Clock | Latch | Outputs |
|---|---|---|---|---|
| SN1 | GPIO 35 | GPIO 36 | GPIO 37 | bit 0 to bit 7 = C4, C#4, D4, D#4, E4, F4, F#4, G4 |
| SN2 | GPIO 38 | GPIO 39 | GPIO 40 | bit 0 to bit 4 = G#4, A4, A#4, B4, C5 |

A high output energises the solenoid.

### Not recorded yet

These were never written down. Fill them in from the machine:

- Supply voltage at the solenoids, and whether anything sits between the power bank and the drivers (boost converter, USB-PD trigger).
- Solenoid model and rated voltage (printed on the coil).
- Driver between the shift registers and the solenoids. An early prototype schematic used DRV8833 boards, which are rated for 10.8 V at most.
- Shift register part number and its supply voltage. The prototype used the 74HC595.
- Exact ESP32-S3 board.

## Build and flash

The folder must be called `carillon`, to match `carillon.ino`.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3 .
arduino-cli upload  --fqbn esp32:esp32:esp32s3 -p <port> .
```

Checked with version 2.0.17 of the `esp32:esp32` core.

## How it plays

- **Playlist.** The 36 tunes are shuffled like a deck of cards: each plays once before any comes back, then the deck is shuffled again. A power cut starts a fresh shuffle.
- **Interval.** `songInterval` in `carillon.ino`, five minutes from the start of one tune to the start of the next.
- **Strike.** A note is a short pulse on its solenoid. The pulse ends by itself; the note length in the score only sets when the next note starts.
- **Watchdog.** If `loop()` stops running for about five seconds the board resets, and `setup()` releases every solenoid.

## Tuning the strikes

All in `carillon.ino`:

| Constant | Meaning |
|---|---|
| `basePulseMicrosec` | Pulse length for one solenoid struck alone (7900 µs). |
| `pulseDelta[13]` | Correction per bell, added to the base. Lengthen for a bell that is too quiet or misses, shorten for one that is choked or strikes twice. |
| `concurrencyExtra` | How much longer a pulse lasts while other solenoids are on at the same time (0.3 = 30% per extra solenoid). Solenoids that share the supply pull more weakly. Raise it if chords drop notes, lower it if chords strike too hard. |

Carol of the Bells has the most simultaneous strikes and is the best test for `concurrencyExtra`.

## Scores

`scores.ino` holds one function per tune. A score is a tempo and a list of measures; a measure is a list of voices that start together; a voice is a list of `{note, duration}` pairs.

```cpp
score.eighth_note_duration_seconds = 2.2 / 8.0;   // length of one duration unit, in seconds
score.melody = {
  { // measure 0
    { {C5, 1.0}, {_A4, 1.0}, {C5, 2.0} },          // voice 0
    { {Rest, 2.0}, {E4, 2.0} }                     // voice 1: E4 sounds together with the second C5
  },
};
```

Notes are `C4` to `C5` with `S` for sharp (`CS4`, `FS4`), plus `Rest`. A4 is written `_A4` because `A4` is a pin name in Arduino. Each tune's header comment says which key it is in and what was done with notes that fall outside the thirteen bells.

To add a tune:

1. Write its function in `scores.ino`.
2. Add a `case` to `scoreByIndex()` in `carillon.ino` and add one to `SCORE_COUNT`.
3. Add the same score to carillon-rust to hear it before flashing.
