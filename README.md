# Carillon

Thirteen tuned hand bells, each struck by its own solenoid. An ESP32-S3 plays one Christmas tune every five minutes from a playlist of 35, and serves a web page on the home WiFi to see what is playing and control it.

The tunes can be listened to without the machine using the preview in [carillon-rust](https://github.com/netgusto/carillon-rust), which renders the same scores to a WAV file.

## Hardware

| Part | What is known |
|---|---|
| Bells | Fuzeau ref. 70610, 13 tuned bells, chromatic from C4 to C5 as named in the code. They sound two octaves higher than their names. |
| Strikers | 13 Heschen HS-0530B push-pull solenoids, one per bell: 12 V, 5 N, 10 mm stroke. Coils measured 7.2 Ω (2026-11-29), so about 1.8 A and 23 W each at 13 V while on. |
| Controller | ESP32-S3-DevKitC-1 type board (a Hornaxys clone), ESP32-S3 chip revision 0.2, 16 MB flash, no PSRAM, programmed through its own USB port (shows up as `/dev/ttyACM0` on Linux). |
| Outputs | One ESP32 pin per bell, wired to its driver input, and one pin (GPIO 41) for the STBY line that keeps every driver asleep until the firmware has set the bell pins low. Until 2026-12-05 two 74HC595 shift registers sat in between. |
| Drivers | 7 red DRV8833 dual H-bridge modules (TB6612-style pinout: AIN2, AIN1, STBY, BIN1, BIN2 / VM, AO1, AO2, BO2, BO1), one bridge per solenoid: 14 bridges for 13 solenoids, one spare. Connected with Dupont jumper wires; the solenoid ribbon cable lands on a Deek-Robot Nano terminal adapter used as a screw-terminal block. The DRV8833 is rated 10.8 V (absolute maximum 11.8 V) and 1.5 A per bridge: the 12 V supply and the 1.7 A solenoids are beyond both. |
| Power | The solenoids need 12 V, as in 2024. Below that the strikes are too weak to sound the bells (seen on 2026-11-29). The solenoid supply measured 13 V at the driver outputs with no coil drawing current. The ESP32 and the solenoid supply must share a ground: a missing ground link silenced two bells in November 2026. The 12 V comes from a USB-C PD power bank, an AMEGAT PBQ2610 (140 W USB PD 3.1, up to 60 W at 12 V, 27,600 mAh), through a USB-C PD trigger that asks it for 12 V and ends in a DC barrel plug (centre positive). A step-down converter module (marked V1426-1420; 5 to 30 V in, fixed 5 V out, 3 A maximum) makes the 5 V for the ESP32 from it. |

Wiring, as the firmware expects it:

| Bell | C4 | C#4 | D4 | D#4 | E4 | F4 | F#4 | G4 | G#4 | A4 | A#4 | B4 | C5 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| GPIO | 4 | 5 | 6 | 7 | 13 | 16 | 17 | 8 | 42 | 9 | 10 | 11 | 12 |

GPIO 41 is the drivers' STBY line (high = awake), with a 10 kΩ resistor to ground.

A high output energises the solenoid. The whole circuit (driver modules, solenoid wiring, power rails) is described in [circuit.md](circuit.md). A PCB for this circuit is drawn in [pcb-v2/](pcb-v2/README.md), not built. [pcb/](pcb/README.md) is the earlier one, for the circuit with shift registers.

## Build and flash

The folder must be called `carillon`, to match `carillon.ino`.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3:EventsCore=0 .
arduino-cli upload  --fqbn esp32:esp32:esp32s3:EventsCore=0 -p <port> .
```

`EventsCore=0` (Arduino IDE: Tools > Events Run On: Core 0) moves the WiFi event handler off the core that times the strikes; the sketch refuses to compile without it. Checked with version 2.0.17 of the `esp32:esp32` core.

With two boards around, upload by the board's serial number rather than `/dev/ttyACM0`, for example `-p /dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_24:EC:4A:00:92:A8-if00` (the carillon's board, its MAC address).

## How it plays

- **Playlist.** The 35 tunes are shuffled like a deck of cards: each plays once before any comes back, then the deck is shuffled again. A tune played from the web page counts as played in the round. A power cut starts a fresh shuffle.
- **Interval.** Five minutes from the start of one tune to the start of the next, changed on the web page (1 to 60 minutes). A tune started from the page restarts the count.
- **Strike.** A note is a short pulse on its solenoid (7 to 14 ms, depending on the bell and the level). The pulse ends by itself; the note length in the score only sets when the next note starts. Each pulse starts a few milliseconds after its note time, earlier for the bells whose striker takes longer to land, so that every strike lands exactly on the beat.
- **Watchdog.** If `loop()` stops running for about five seconds the board resets, and `setup()` releases every solenoid.

## Web control

On the home WiFi the carillon answers at **http://carillon.local/** (or its address on the network). The page shows the tune playing with its progress, the next tune and when it starts, and the playlist with what has been played in the current round. Tap a tune to play it now. It also has Stop, Next tune, auto play on or off, the interval and the volume level (light, soft or loud, from the next tune on). The **Light strength** row adds 0, 0.1, 0.2, 0.3, 0.4, 0.5, 1, 1.5 or 2 ms to every light strike, or takes 0.5, 1, 1.5 or 2 ms off it, from the next strike on. Light is calibrated at the very edge of ringing and that edge moves (thresholds drifted up to 1 ms within an hour during calibration; room temperature, the supply and bells shifting all move it), so when a bell goes quiet on light after a while, raise it a step instead of recalibrating, and lower it when the strikes have become too strong. In the **Bell test** card, tapping a bell strikes it, and −0.1 and +0.1 then shorten or lengthen that one bell's strike at the level chosen there, a tenth of a millisecond at a time (up to 3 ms either way); the page shows the resulting pulse. These settings and the per-bell changes are kept on the board across power cuts and firmware updates. To make a per-bell change permanent in the code, add it to `pulseUs` in `carillon.ino` and put the bell back to 0 on the page.

The **Bell test** card helps find a bell that does not ring: tap one of the 13 bells (C4 to C5, numbered 1 to 13) to strike it once with its calibrated pulse, or play the chromatic scale, up and down at half a second per bell, which lights each bell on the page as it is struck. It has its own light, soft or loud choice, and neither counts as a tune played nor moves the schedule.

The page talks to a small JSON API, handy for scripts:

| Request | Does |
|---|---|
| `GET /api/state` | What is playing, elapsed and total time, the next tune and when, the shuffle, the settings, WiFi, and the strike timing figures below |
| `GET /api/tunes` | Titles and lengths, in playlist order |
| `POST /api/play?tune=N` | Play tune N now (0 to 34) |
| `POST /api/stop`, `POST /api/next` | Stop the tune; play the next tune of the shuffle now |
| `POST /api/settings?auto=0\|1&interval=SECONDS&level=0\|1\|2&lightBoost=0\|100\|200\|300\|400\|500\|1000\|1500\|2000` | Change any of the settings (`lightBoost` in microseconds) |
| `POST /api/test/scale?level=0\|1\|2` | Bell test: the chromatic scale (stop it with `/api/stop`) |
| `POST /api/test/bell?bell=0..12&level=0\|1\|2` | Bell test: strike one bell, when no tune is playing |

### WiFi setup

The board joins the network saved in its flash and rejoins it by itself after a power cut or a router restart. When it has no network saved, or cannot reach its network for two minutes, it also opens an open WiFi network called **Carillon**. Join it with a phone and open http://192.168.4.1/ (phones usually offer the page by themselves): choose the network, type its password and tap Join. The board saves the network once it has joined it, and closes the Carillon network three minutes later. Its tunes keep playing meanwhile.

### Timing is not disturbed by the network

The strikes are timed in software, in `loop()`, and a light strike is only about 0.25 ms of pulse above silence, so the network must never delay `loop()` while a solenoid is on:

- `loop()` has core 1 to itself. WiFi is started from a task on core 0 (so its interrupt is on core 0), the web server, mDNS and DNS servers run on core 0, and the build puts the WiFi event handler on core 0 (`EventsCore=0`).
- The web page and `loop()` share nothing but a command queue and a status snapshot copied under a spinlock.
- Reading or writing flash pauses both cores. Starting WiFi happens in `setup()`, before the first tune. Saving settings, saving a WiFi network and opening or closing the Carillon network wait for a gap between tunes, and hold the next tune back while they run.
- The firmware checks itself: for every tune it records the longest pause of `loop()` while a solenoid was on (the most any pulse can have run long) and the latest a strike started. The page footer shows the last tune's figure; `/api/state` has both, and the worst since start-up. Measured on 2026-11-29 on Carol of the Bells and Silent Night: the longest pause was 62 to 117 µs with no web traffic and 113 to 122 µs with 8 clients sending about 60 requests a second; strikes started at most 16 µs late. A calibration step is 250 µs.

## Volume levels and calibration

The machine has three volume levels: **light** (the lightest strike that rings every time), **soft** (a gentle strike with a fuller note, a few dB above light) and **loud** (the loudest strike that still rings cleanly, about 3 to 8 dB above soft). Each has its own calibration in `carillon.ino`, section 5, measured per bell on 2026-11-29 **on the 12 V supply**:

- the pulse length of every bell;
- every bell's travel time, so that each strike lands on its beat and the bells of a chord land together instead of as two close hits;
- how much longer, and how much earlier, pulses must be when several solenoids are on at once (they share the supply and pull more weakly);
- a cap on the pulse length, past which the striker would only press on the bell and dull it.

`defaultLevel` sets the level every tune starts at (light). A score can switch level anywhere, see below.

[CALIBRATION.md](CALIBRATION.md) explains what the values mean, how they were measured and how to measure them again with `calibration/calibrate.py` and the strike-test firmware in `calibration/striketest/`. Recalibrate if the supply, a solenoid, a striker or a bell changes.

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

To change the volume inside a tune, put `{Light, 0}`, `{Soft, 0}` or `{Loud, 0}` in any voice: every strike from that moment on, in all voices, uses that level, until the next marker. The level carries over to the following measures. A tune without markers plays at `defaultLevel`.

```cpp
{ {Loud, 0}, {C5, 2.0}, {G4, 2.0}, {Light, 0}, {E4, 4.0} }   // C5 and G4 loud, E4 light
```

To add a tune:

1. Write its function in `scores.ino`.
2. Add a `case` to `scoreByIndex()` in `carillon.ino`, its title to `SCORE_TITLES` (shown on the web page) and one to `SCORE_COUNT`.
3. Add the same score to carillon-rust to hear it before flashing.
