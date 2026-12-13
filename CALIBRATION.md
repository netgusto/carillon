# Strike calibration

How hard and when each solenoid strikes its bell is set by a calibration table in `carillon.ino`, with one set of values per volume level: **light**, **soft** and **loud**. This file explains what the values mean, how they were measured on 2026-11-29, and how to measure them again.

**All of it is only valid on the 12 V supply the solenoids had when it was measured.** Pulse lengths, travel times and the chord corrections all change with the supply voltage, and the chord corrections also depend on how much current the supply can give. Recalibrate after any of these:

- a different supply, adapter or power bank;
- a solenoid replaced, or a striker or bell moved, bent or re-glued;
- bells that start to sound weak, dull, buzzy or miss, or chords that sound like two hits.

A full calibration takes about 40 minutes, most of it the machine striking on its own.

## What the strike looks like

A strike is one current pulse through a solenoid (Heschen HS-0530B, 12 V, about 1.7 A). Measured on this machine:

- **Threshold.** Below a certain pulse length the striker does not reach the bell hard enough and the bell stays silent. The threshold is sharp: within 0.25 to 0.5 ms a bell goes from never ringing to ringing on every strike. It ranges from about 6.5 ms to 9.5 ms depending on the bell (F#4 was unreliable up to about 11 ms in one sweep, reliable from 9.25 ms in another).
- **Drift.** The thresholds move. Two sweeps 40 minutes apart on 2026-11-29 found every threshold 0 to 1 ms lower the second time (D4 by at least 1 ms). Temperature, the supply and parts settling after the machine was moved are the likely causes. A level set right at one measurement of the threshold can therefore miss on another day; the light level uses the highest threshold seen.
- **Travel.** The striker lands about 11 to 12 ms after the pulse starts. Above the threshold, a longer pulse makes it land a little sooner; past about 11 ms the landing time stops changing, because the striker is already on the bell when the pulse ends.
- **Damping.** A pulse that lasts longer than the travel keeps pressing the striker against the bell. The bell's attack is damped and the strike sounds harsher (the clack stays, the note drops). Most bells are loudest around 12 to 14 ms and lose 5 to 10 dB beyond.
- **Geometry.** The bells that need longer pulses are also the ones whose striker lands later, which points to a larger gap between striker and bell. With the strikers mounted alike, the smaller (higher) bells sit farther from them: C4, the largest bell, rings from 7 ms; B4 needs 9.5 ms and lands 2 to 3 ms later. D4 and F#4 behave as if their strikers sat farther back than their neighbours'; closing those gaps would let them ring with gentler pulses.
- **Chords.** Solenoids that are on together share the supply, so each pulls more weakly: their strikers land later and, without a longer pulse, softer bells stop ringing altogether (at the soft level, every note of a three-bell chord was lost). The firmware lengthens the pulses while they overlap and starts them earlier so the chord still lands together.

## The calibration table

`carillon.ino`, section 5, holds one `LevelCalibration` per level:

| Field | Meaning |
|---|---|
| `pulseUs[13]` | Pulse length for the bell struck alone, in microseconds. |
| `impactUs[13]` | When the striker lands after its pulse starts, in microseconds after the fastest bell of any level. Only the differences matter. The firmware starts each pulse later by (slowest travel minus this one), so that every strike lands on its beat and the bells of a chord land together. |
| `chordStretch`, `chordStretch2` | Pulse lengthening while other solenoids are on: with k extra solenoids on, each pulse lasts 1 + `chordStretch`·k + `chordStretch2`·k² times as long. Applied continuously while pulses overlap, so it also covers chords and chord sizes that were never measured. The square term is there because the supply sags more than in proportion as coils are added: at the light level pairs need ×1.15 but triads ×1.42. |
| `chordLagUs` | How much later the strikers land per extra bell struck together. Used with `impactUs` to start chord notes earlier. |
| `maxPulseUs` | No pulse ever lasts longer than this, however many solenoids are on (past it the striker only presses on the bell). |

`defaultLevel` is the level every tune starts at (light). A score switches level from any point with `{Light, 0}`, `{Soft, 0}` or `{Loud, 0}` (see the README). Notes whose times are within 2 ms of each other count as one chord; chords of up to 4 bells are aligned exactly (`ALIGN_MAX_CHORD`), bigger ones as closely as possible.

The firmware does this with almost no work while playing: the alignment is computed once per measure when the measure is scheduled, and while playing, each loop pass only does 13 multiply-adds to spend the pulses.

## How each value is chosen

**Light** (the lightest strike that rings). Per bell, the lowest pulse that rang on every strike in a sweep in 0.25 ms steps with 8 strikes per step, and on every longer pulse. Because the thresholds drift, the sweep is done at least twice, apart in time, and the highest result is kept. No margin is added beyond that: if a bell starts to miss at the light level, add 0.25 ms to it.

**Soft** (a gentle strike that still gives a clear note every time). Per bell, the shortest pulse that

1. rang on every strike there and at every longer pulse,
2. is at least 1.5 ms past the threshold (a margin against the threshold drifting by 0.5 ms between sessions and against the supply sagging), and
3. gives a note within 6 dB of the bell's full tone (its level at 12 ms and above).

It is not the gentlest strike (that is the threshold, where the note is thin and a small drift silences it) and not the loudest.

**Loud** (the loudest strike that still rings cleanly). Per bell, the shortest pulse within 0.5 dB of its loudest note, one step (1 ms) shorter if the next step loses more than 3 dB (the striker starting to damp the bell). Past this, strikes only get harsher, not louder.

**Travel (`impactUs`).** Each bell struck alone at its pulse of every level, three times, in one recording. The board reports its own time of every strike; a straight line ties the board clock to the recording, and what is left is each bell's travel time, up to one constant shared by all bells.

**Chords (`chordStretch`, `chordStretch2`, `chordLagUs`).** Three-bell chords and pairs, struck with several stretches, against the same bells struck alone in the same recording; consecutive chords share no bell, 2 s apart, so a note still ringing cannot hide a lost one. For pairs and for triads separately, keep the smallest stretch with no lost note (a note more than 10 dB below the same bell alone): chord notes then ring at about their solo level (a larger stretch makes harmonies louder than the melody). With f2 the factor kept for pairs and f3 for triads, `chordStretch2` = (f3 − 2·f2 + 1) / 2 and `chordStretch` = f2 − 1 − `chordStretch2`; if both come out as the same stretch per extra bell, `chordStretch2` is 0. The lag is how much later the first strike of a chord lands than its fastest bell alone, divided by the number of extra bells. It cannot be measured per bell from a microphone (the clicks of the bells of a chord merge, and a bell's own note builds up too slowly to time it), so the model uses one lag per level for every bell.

## Procedure

You need: the machine on its 12 V supply, a laptop with a microphone (the laptop's own is fine), Python 3 with `pyserial`, `arduino-cli` with the `esp32:esp32` core, PipeWire or PulseAudio (`parecord`), and a quiet room. Keep the laptop in the same place, 1 to 2 m from the bells, and do not touch the microphone level during a session: levels are compared only within one recording, but the thresholds use the level too.

1. **Load the strike tester** (the solenoids can stay powered: it only strikes on command):

   ```sh
   arduino-cli compile --fqbn esp32:esp32:esp32s3 --board-options CDCOnBoot=cdc calibration/striketest
   arduino-cli upload  --fqbn esp32:esp32:esp32s3 --board-options CDCOnBoot=cdc -p /dev/ttyACM0 calibration/striketest
   ```

   Over USB it takes `s <bell> <µs>` (one bell), `p <bell> <µs> [<bell> <µs> ...]` (several bells together, each its own pulse) and `m <bitmask> <µs>`. Bells are numbered 0 (C4) to 12 (C5). Pulses are capped at 30 ms. It answers `ok ... <board time in µs>`.

2. **Threshold and soft level** (13 minutes):

   ```sh
   cd calibration
   python3 calibrate.py plan threshold --skip 1 7 > threshold.plan.json   # --skip: bells that cannot be struck
   python3 calibrate.py run threshold.plan.json DATA/threshold
   python3 calibrate.py analyse threshold DATA/threshold
   ```

   It strikes every bell from 5.5 to 14 ms in 0.5 ms steps, four times each, in a shuffled order that never strikes the same bell twice in a row. The report gives, per bell, how many strikes rang at each length, the note level, the threshold and the suggested soft pulse.

   **Light level** (13 minutes, twice): a fine sweep around each bell's threshold from the run above, 0.25 ms steps, 8 strikes per step. Give each bell a window from 1 ms under its threshold to 1.5 ms over it (widen it if a bell rings at the bottom of its window):

   ```sh
   python3 calibrate.py plan threshold --skip 1 7 --step 0.25 --reps 8 --gap 0.8 \
       --window 0:6-8.5 2:7.5-10 3:6.5-9 4:6.5-9 5:6-8.5 6:9-12.5 8:6-8.5 9:6-8.5 10:8-10.5 11:8.5-11 12:7.5-10 > light.plan.json
   python3 calibrate.py run light.plan.json DATA/light
   python3 calibrate.py analyse threshold DATA/light      # "rings every time from" = light
   ```

   Run it again at least half an hour later (`--seed` with another number shuffles differently) and keep, per bell, the higher result.

3. **Loud level** (6.5 minutes): the same with `plan loud` / `analyse loud` (11 to 19 ms, 1 ms steps, three times). The report also shows how fast each note dies away, the note against the clack, any second hit, and the travel time against the pulse.

4. **Enter the three pulse rows** in `carillon.ino` (`pulseUs` of each level). The remaining steps read them from there.

5. **Travel** (1 minute): `plan travel`, `run`, `analyse travel`. The report ends with the two `impactUs` rows to paste in.

6. **Chords** (about 4 minutes per level): `plan chords --level light --stretch 0.12 0.15 0.18 0.21 0.25` (and the same for soft and loud with stretches around their current values), `run`, `analyse chords`. Pick each level's `chordStretch`, `chordStretch2` and `chordLagUs` from the summary lines as described above. Without `--stretch`, `plan chords` uses the firmware's own values, to check them.

7. **Put the firmware back** (`arduino-cli upload ... .` from the sketch folder, without the board options), and listen to a few tunes, especially Carol of the Bells (most chords).

8. **Keep the data.** Compress the recordings (`gst-launch-1.0 filesrc location=x.wav ! wavparse ! audioconvert ! flacenc ! filesink location=x.flac`) and put them, with their `.json` logs, the plans and the analysis reports, in `calibration/data/<date>/`, then commit. `calibrate.py analyse` reads the FLAC files directly, so any session can be re-analysed later, for example `python3 calibrate.py analyse travel data/2026-11-29/triads`. A session is about 100 MB.

## 2026-11-29

Machine on a 12 V supply (what provides it was not recorded), laptop microphone 1 to 2 m away. The solenoids were then driven through two shift registers; since 2026-12-05 each bell has its own ESP32 pin ([circuit.md](circuit.md)), and nothing has been measured again since. C#4 and G4 were not wired and could not be measured; their values in `carillon.ino` are placeholders. The recordings (FLAC), strike logs (`.log.json`), plans (`.plan.json`) and analysis reports (`analysis-*.txt`) are in `calibration/data/2026-11-29/`:

| Recording | What it is |
|---|---|
| `thresh`, `plateau` | 5.5 to 11 ms in 0.5 ms steps and 12 to 14 ms, 4 strikes each: thresholds and soft level |
| `light` | 0.25 ms steps around each threshold, 8 strikes each, 40 minutes after `thresh`: light level |
| `loud` | 11 to 19 ms, 3 strikes each: loud level |
| `triads` | every bell at its soft and loud pulse, then chords at both levels: travel and chords |
| `tc3` | every bell at its pulse of all three levels, then light chords at +25 to +50%: travel and chords |
| `c4` | light chords at +10 to +25% (G#4 still at its old 7 ms) |
| `c5` | light chords at +12 to +21% with the final light pulses, consecutive chords sharing no bell |
| `chordlow` | the first soft chord test |
| `softpick` | the scale at three soft candidates |
| `fs4` | F#4 from 9 to 11 ms, 12 strikes per step, with E4, F4 and G#4 at their light pulse |
| `gs4` | G#4 from 6.75 to 8.5 ms, 12 strikes per step, with E4, F4, F#4 and A4 at their light pulse |
| `sweep1`, `sweep2`, `chords2`, `check` | first explorations, before the rules above were settled |

### Pulses

| Bell | Threshold (`thresh`) | Threshold (`light`, 40 min later) | Light | Soft | Loud |
|---|---|---|---|---|---|
| C4 | 7.0 ms | 6.75 ms | 7.0 ms | 9.5 ms | 12 ms |
| C#4 | not measured | | 8 ms | 10 ms | 13 ms |
| D4 | 8.5 ms | 7.5 ms or less | 8.5 ms | 10 ms | 13 ms |
| D#4 | 7.5 ms | 7.0 ms | 7.5 ms | 9.5 ms | 13 ms |
| E4 | 7.5 ms | 7.25 ms | 7.5 ms | 9 ms | 12 ms |
| F4 | 7.0 ms | 6.5 ms | 7.0 ms | 9 ms | 12 ms |
| F#4 | unreliable up to 11 ms | 9.25 ms | 9.75 ms | 12 ms | 13 ms |
| G4 | not measured | | 8 ms | 10 ms | 13 ms |
| G#4 | 7.0 ms | 7.0 ms | 8.0 ms | 9 ms | 12 ms |
| A4 | 7.0 ms | 6.75 ms | 7.0 ms | 9 ms | 12 ms |
| A#4 | 9.0 ms | 8.5 ms | 9.0 ms | 10.5 ms | 13 ms |
| B4 | 9.5 ms | 9.0 ms | 9.5 ms | 11.5 ms | 14 ms |
| C5 | 8.5 ms | 8.25 ms | 8.5 ms | 10.5 ms | 13 ms |

Light is the higher of the two thresholds, except F#4 and G#4, measured again after listening to tunes at the light level: F#4 (then 11.25 ms) was far too loud and G#4 (then 7 ms) thin and sometimes silent. Sweeps `fs4` and `gs4`, 12 strikes per 0.25 ms step with neighbours at their light pulse for comparison, an hour after `light`: F#4 rang on every strike from 9.0 ms (clearly from 9.25 ms), G#4 missed 3 of 12 at 7.0 ms and 1 of 12 at 7.5 ms and rang on every strike from 7.75 ms. Thresholds drift both ways (F#4 had missed up to 11 ms in `thresh`; G#4 had rung on every strike at 7.0 ms twice), so both were set 0.25 to 0.5 ms above the last pulse that rang every time: F#4 9.75 ms, G#4 8.0 ms. Their whole ring is then level with their neighbours'. F#4's wandering threshold suggests friction or misalignment in its striker.

**Changed by ear, 2026-12-05.** After a week of playing, some bells no longer rang on light, and the firmware got a light strength setting on the web page that adds 0.1 to 2 ms to every light strike. With it at +0 to +0.5 ms, F#4 stood out as too loud and C4 as too quiet. In three rounds by ear, F#4's light pulse went down 1.5 ms, from 9.75 to 8.25 ms, well below the 9.0 ms from which it rang on every strike in `fs4`: if it drops notes, this is the first value to raise. C4, the quietest bell, went up 0.7 ms, from 7.0 to 7.7 ms; C5, B4 and G4 went up 0.5 ms, to 9.0, 10.0 and 8.5 ms. Then every light pulse went down 0.2 ms, D4, E4 and F4 went back up 0.3 ms, C#4 went down another 0.2 ms, F#4 up 0.2 ms and F4 up 0.1 ms: F#4 ends at 8.25 ms, C4 at 7.5, C#4 at 7.6, D4 at 8.6, E4 at 7.6, F4 at 7.2, G4 at 8.3, B4 at 9.8 and C5 at 8.8, and the other bells (D#4, G#4, A4, A#4) 0.2 ms under the light row of the table below. None of these was measured; the table below keeps the 2026-11-29 values.

**Changed by ear, 2026-12-06.** After the rewiring (each bell on its own ESP32 pin, no shift registers), the light strikes were too strong. With the light strength at 0, each bell was set with the −0.1 and +0.1 buttons of the Bell test card, and the result was written into the light row of the table: C4 6.2 ms (−1.3), C#4 6.4 (−1.2), D4 7.3 (−1.3), D#4 7.0 (−0.3), E4 7.2 (−0.4), F4 7.0 (−0.2), F#4 7.55 (−0.7), G4 8.0 (−0.3), G#4 7.3 (−0.5), A4 6.8 (unchanged), A#4 8.1 (−0.7), B4 9.8 (unchanged) and C5 7.9 (−0.9). Nothing was measured: the soft and loud rows, the impact delays and the chord stretch are still those of 2026-11-29.

**Changed by ear, 2026-12-13.** With the replacement ESP32 board and the replacement D1 driver module in place, the light pulses were set again the same way, with the light strength at 0: C4 6.0 ms (−0.2), C#4 6.3 (−0.1), D4 7.1 (−0.2), D#4 6.7 (−0.3), E4 6.8 (−0.4), F4 6.6 (−0.4), F#4 7.55 (unchanged), G4 7.5 (−0.5), G#4 6.9 (−0.4), A4 6.5 (−0.3), A#4 8.0 (−0.1), B4 9.2 (−0.6) and C5 7.9 (unchanged). Since 2026-12-05 every light pulse has gone down, by 0.3 ms (A4) to 1.5 ms (C4 and D4).

In `fs4` and `gs4` the swept bell was struck every one to two seconds, so its previous note was still sounding at each strike. The first analysis of those sweeps counted a strike as rung only if its note rose 15 dB above what was sounding, and wrongly reported misses (F#4 seemed to need 10.25 ms). A real strike in that situation adds 4 to 20 dB and a miss adds nothing; `calibrate.py` now counts a rise of 3 dB.

The soft pulses were chosen by hand with the rule above from `thresh` and `plateau`; `calibrate.py analyse threshold thresh --full plateau` gives the same within 0.5 ms (the choice hangs on differences of about 0.5 dB). B4 and F#4 were taken from `plateau`. The loud pulses are exactly what `analyse loud` suggests.

Loudness, same bell, same recording (`tc3` and `triads`): soft is a median 8.2 dB above light, but the gap is uneven (3 dB for F#4, 12 dB for C4, 22 dB for G#4: at its light pulse G#4 rings, but thinly). Loud is 3 to 8 dB above soft (median 4.5 dB). C4 is the quietest bell at every level, about 10 to 25 dB under the others at the microphone, whatever the pulse.

### Travel

Milliseconds after the fastest strike (F4 and G#4 at the loud level). Soft and loud: the mean of `triads` and `tc3`, which agree within ±0.5 ms with no offset between them. Light: `tc3` only. Repeated strikes of a bell landed within ±0.5 ms at the soft and loud levels, within ±1.3 ms at the light level (a strike right at the threshold is less regular).

| | C4 | D4 | D#4 | E4 | F4 | F#4 | G#4 | A4 | A#4 | B4 | C5 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| light | 5.1 | 3.4 | 4.3 | 5.2 | 2.4 | 2.4 | 5.2 | 5.0 | 4.0 | 6.1 | 4.9 |
| soft | 1.4 | 2.5 | 1.9 | 2.0 | 0.8 | 2.0 | 1.1 | 1.8 | 2.8 | 3.7 | 2.6 |
| loud | 0.7 | 1.7 | 0.9 | 0.7 | 0 | 1.6 | 0 | 0.7 | 1.7 | 3.1 | 2.6 |

C#4 and G4 use the median of their level.

### Chords

Pairs and triads, against the same bells struck alone at the same level in the same recording:

| Level | Stretch per extra bell | Bells in a chord against alone | Lost notes | First strike, per extra bell |
|---|---|---|---|---|
| light | +12% | pairs −4.6 dB, triads −45 dB | 34 of 56 | |
| light | +15% | **pairs −0.5 dB**, triads −5.3 dB | **pairs 0**, triads 10 of 36 | |
| light | +18% | pairs +0.4 dB, triads −1.0 dB | pairs 0, triads 2 of 36 (C4) | |
| light | +21% | pairs +1.6 dB, **triads +1.9 dB** | **0** | pairs at +15%: +0.6 ms; triads at +21%: +0.2 ms per extra bell; **kept +0.3 ms** |
| light | +25% | +3.5 to +4 dB (harmonies heard as too loud) | 0 | |
| soft | none | triads −40 dB | 36 of 36 | |
| soft | +12% | triads −3.0 dB, pairs −1.3 dB | 0 | |
| soft | +18% | triads −0.9 dB | 0 | +1.3 ms |
| soft | **+25%** | **triads +1.2 dB, pairs +1.4 dB** | **0** | **+1.0 ms** |
| loud | none | triads −7.4 dB | 4 of 36 | +1.8 ms |
| loud | **+12%** | **triads −3.1 dB, pairs −0.9 dB** | **0** | **+1.4 ms** |
| loud | +25% | triads −6.4 dB (damped) | 6 of 36 | +1.5 ms |

The light rows are from `c5`, after F#4 and G#4 were reset (earlier runs, `tc3` and `c4`, lost G#4 notes because its light pulse was then at its threshold, and +25% was kept; harmonies then sounded too loud). Kept: light `0.09f, 0.06f, 300` (pairs ×1.15, triads ×1.42, four bells ×1.81), soft `0.25f, 0.0f, 1000`, loud `0.12f, 0.0f, 1400`, all capped at 18 ms. At the soft and loud levels pairs and triads fitted one stretch per extra bell. At the loud level the pulses already last about as long as the travel, so stretching them more presses the strikers on the bells.

### Other observations

- E4 showed a second clack burst from 13 ms on at the loud level, possibly a bounce of its striker. Its loud pulse is 12 ms.
- The 2024 firmware used 6.4 to 9.4 ms, at or below most of these thresholds, which is why several bells were silent when the machine was revived.
