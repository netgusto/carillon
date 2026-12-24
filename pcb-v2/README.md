# Carillon PCB, revision 2

A carrier board for the machine as it is wired since 2026-12-06: each bell on its own ESP32 pin, no shift register, no 3.3 V converter. The ESP32 board, the seven DRV8833 modules and the 5 V converter plug into sockets, and the wiring between them becomes tracks. The board adds what the hand-wired machine lacks: a protection resistor on every line to the drivers, a fuse, a way to measure the 12 V, and a hole for every unused pin of the ESP32 board. **Three boards were ordered from AISLER on 2026-12-14 with the files of this folder; none is assembled yet.** Revision 1, for the earlier circuit, is in [../pcb/](../pcb/README.md).

![The board, top side](board.png)

- **Board**: 156.2 x 95.3 mm, two layers, through-hole parts only.
- **Schematic**: [schematic.pdf](schematic.pdf), or `carillon.kicad_sch` in KiCad 10.
- **Manufacturing files**: `carillon-v2-gerbers.zip` (Gerber layers and drill file), written by the build.
- **Checks**: KiCad reports no violation on the schematic (ERC) nor on the board (DRC), no unconnected pad and no difference between the two. The build also compares the board with the firmware: the 13 bell paths and the STBY line against `NOTE_PINS` and `DRIVERS_AWAKE_PIN` in `carillon.ino`.

**C4 on this board, since 2026-12-15.** The board was drawn with C4 on GPIO 4. On the ESP32 board fitted on 2026-12-13 that pin is damaged, and the firmware now strikes C4 from GPIO 14 ([circuit.md](../circuit.md)). On this board GPIO 14 is the spare line: R15, D3.BIN2, D3.BO2 and pin 14 of J1, the last one. So with that ESP32, wire C4's solenoid to the last pin of J1 (the spare) and leave the first one empty. With an ESP32 whose GPIO 4 works and `NOTE_PINS` back to 4, C4 goes on the first pin as labelled. Until one of the two is changed, `tools/check_firmware.py` reports the C4 line as not matching, and `tools/build.sh` stops there.

## The circuit

One bell: ESP32 pin → 2.2 kΩ → xIN2 of a driver channel → xO2 → J1 → solenoid → GND. xIN1 of every channel is grounded.

| J1 pin | Bell | GPIO | Driver channel |
|---|---|---|---|
| 1 | C4 | 4 | D7.A |
| 2 | C#4 | 5 | D7.B |
| 3 | D4 | 6 | D6.A |
| 4 | D#4 | 7 | D6.B |
| 5 | E4 | 13 | D5.A |
| 6 | F4 | 16 | D5.B |
| 7 | F#4 | 17 | D4.A |
| 8 | G4 | 8 | D4.B |
| 9 | G#4 | 42 | D1.A |
| 10 | A4 | 9 | D1.B |
| 11 | A#4 | 10 | D2.A |
| 12 | B4 | 11 | D2.B |
| 13 | C5 | 12 | D3.A |
| 14 | spare | 14 | D3.B |

- **The GPIO of each bell is the firmware's**, so the same firmware runs on the hand-wired machine and on this board.
- **The driver channel of some bells is not the hand-wired one** ([circuit.md](../circuit.md)): bells 3, 4, 7 to 10 and 13 sit on other channels here. On a board the pairing is free, and this one lets the 14 solenoid tracks reach J1 in bell order without crossing.
- **STBY**: the STBY pin of every driver is on GPIO 41 through R16 (1 kΩ), and R1 (10 kΩ) holds it low. The drivers sleep, with their outputs off whatever their inputs do, from power-on, during a reset and while the ESP32 is flashed; the firmware raises GPIO 41 once every bell pin is low.
- **Spare channel**: D3.B, on J1 pin 14 and GPIO 14. The firmware uses GPIO 14 for C4 since 2026-12-15 (see above).
- **Protection resistors**: R2 to R15 (2.2 kΩ) sit in the lines of S1 to S14, R16 (1 kΩ) in the STBY line. The DRV8833 runs above its rated supply voltage here (see [circuit.md](../circuit.md)); a driver channel died and an ESP32 board stopped working in December 2026. When a driver fails and puts 12 V on its input, the resistor keeps the ESP32 pin to about 4 mA. They lie flat under the ESP32 board, so that board must stand on socket strips.
- **Power**: 12 V on the screw terminal J4 (the machine's barrel jack is wired to it), through the fuse F1, to VM of the drivers and to PS1, which makes 5 V for the 5V pin of the ESP32 board. C3 (1000 µF on the 12 V) is optional: leave it out to keep the supply as it was calibrated.
- **Fuse and diode**: F1 is a 5x20 mm fuse, 5 A slow-blow, the rating of the solenoid ground wire. D8 (1N5822) sits across the 12 V behind the fuse: with the supply wired backwards it conducts and holds the board at about -0.5 V until the fuse blows or the supply shuts down.
- **12 V measurement**: R17 (100 kΩ) and R18 (22 kΩ) divide the 12 V by 5.55 for GPIO 1, an analogue input; C1 (100 nF) steadies it at the pin. 12 V reads 2.16 V, and the input's 3.1 V limit is 17 V. The firmware does not read it yet. Without R17, GPIO 1 is a free pin.
- **J1, solenoids**: along the top edge at the right, C4 at the left, C5 then the spare at the right. The 14 tracks run between the two rows of drivers, up the right side of the board and back under the header.
- **J2, solenoid ground**, left of J1: the second wire of every solenoid meets on the distributor board. Bring that ground back to J2 with a wire sized for 5 A. Both screws of J2 are ground: one wire is enough, the second screw is there because the terminal block has two.
- **Antenna**: no copper under the ESP32 antenna, and no bell line beside or above it. On the hand-wired machine the WiFi stopped joining at full power once the bell wires were on the header.

Not on this board, like on the machine: pull-downs on the bell lines (the drivers have their own, and sleep until the firmware runs).

## Expansion zone

Two columns of holes on a 2.54 mm grid, right of the ESP32 board, for pin headers. Column 1 repeats the right pin row: each hole faces its pin and carries the same name. Column 2 holds the unused pins of the left row and the supplies. The pins of the bells (4 to 14, 16, 17, 42) and of STBY (41) have no hole.

| Column 1, top to bottom | Column 2, beside 40 to 0 | Column 2, beside the lower GND |
|---|---|---|
| GND, TX, RX, 1, 2, then 40, 39, 38, 37, 36, 35, 0, 45, 48, 47, 21, 20, 19, GND, GND | 3V3, RST, 15, 18, 3, 46, GND | 5V |

Not every pin is free on every board:

| Pin | Keep in mind |
|---|---|
| 1 | The 12 V measurement, when R17 is fitted |
| TX, RX | The serial console, shared with the board's serial USB socket |
| 19, 20 | The data lines of the board's native USB socket |
| 0, 3, 45, 46 | Read by the ESP32 at reset to choose how it starts: nothing may pull them at that moment |
| 35, 36, 37 | Used by the memory on modules with 8 MB of PSRAM (names ending in R8), free on the others |
| 38 or 48 | The RGB LED of the board, depending on its version |
| 3V3 | From the regulator of the ESP32 board: a few hundred mA at most |

## Dimensions the board relies on

All were taken from the machine's own modules; none is assumed any more. Printing [board-1to1.pdf](board-1to1.pdf) at 100 % and laying the modules on the paper remains a cheap last check.

| What | Value | Where to change it |
|---|---|---|
| ESP32 board, distance between its two pin rows | 25.4 mm (measured at about 25 mm; official boards have 22.86 mm) | `ESP32_ROW_SPACINGS` |
| DRV8833 module, distance between its two pin rows | 15.24 mm (measured at 15.3 mm) | `DRV_ROW_SPACING` |
| DRV8833 module, pin order | Read on the modules, both sides from the VM end: input side NC, AIN2, AIN1, STBY, BIN1, BIN2, NC, GND; output side VM, NC, GND, AO1, AO2, BO2, BO1, GND | `DRV_INPUT_SIDE`, `DRV_OUTPUT_SIDE` |
| 5 V converter | Four pins at the corners of a rectangle: IN+ and IN- 7 mm apart at one end, OUT+ and OUT- at the other end, 14.8 mm away. IN+ and OUT+ are on the same long side | `BUCK_WIDTH`, `BUCK_LENGTH` |

The fuse holder is the one part not checked against a real one: the board has two 1.5 mm holes 22.6 mm apart, which takes the usual 5x20 mm holders for boards (pins 22.5 or 22.6 mm apart). The 12 V barrel jack is wired to the screw terminal J4; the board has no jack.

The constants are at the top of `tools/design.py`; see Regenerating.

## Parts

| Reference | Part |
|---|---|
| A1 | 2 socket strips 1x22, 2.54 mm, for the ESP32-S3-DevKitC-1 type board |
| D1 to D7 | 14 socket strips 1x08, for the DRV8833 modules |
| PS1 | 4 header pins, for the 5 V converter |
| J1 | Pin header 1x14, 2.54 mm |
| J2, J4 | 2 screw terminals, 2 pins, 5.08 mm |
| J5 | Pin headers 2.54 mm, cut to length, where wanted in the expansion zone |
| R1 | 10 kΩ |
| R2 to R15 | 14 x 2.2 kΩ, 1/4 W axial, under the ESP32 board |
| R16 | 1 kΩ, under the ESP32 board |
| R17, R18, C1 | 100 kΩ, 22 kΩ, 100 nF ceramic with 5 mm between its legs (the 12 V measurement, optional) |
| F1 | Holder for a 5x20 mm fuse, for boards, pins 22.5 or 22.6 mm apart, and a 5 A slow-blow fuse |
| D8 | 1N5822, a 3 A 40 V Schottky diode (optional); the band is at the end marked K |
| C3 | 1000 µF 25 V electrolytic, 10 mm, 5 mm pitch (optional) |
| H1 to H4 | M3 holes |

Solder the resistors under the ESP32 board and C1 first, flat on the board, then the socket strips. A1, D1 to D7 and PS1 go on sockets or header pins; none is soldered in.

Tracks: 0.8 mm for each solenoid, 3 mm for the 12 V under the drivers, 0.3 mm for signals. Ground is a filled area on both sides.

## Regenerating

The schematic and the board are written by the scripts in `tools/` from one description, `tools/design.py`. To change a pin or a spacing, edit it there and run:

```sh
tools/build.sh
```

It rewrites the schematic and the board, routes the board, compares it with `carillon.ino`, runs KiCad's two checks (it stops on any mismatch or violation) and exports the PDFs, the picture and the manufacturing files. It needs `kicad-cli` from KiCad 10 and, for the board, the Python of the KiCad Flatpak (`tools/kpy`).

**The scripts overwrite `carillon.kicad_sch` and `carillon.kicad_pcb`.** Changes made by hand in KiCad are lost on the next run, so from the first manual edit on, keep working in KiCad only.

| File | What it does |
|---|---|
| `tools/design.py` | Parts, pins and nets; the dimensions above |
| `tools/gen_sch.py` | Draws the schematic, writes the symbol library and the project file |
| `tools/gen_pcb.py` | Writes the footprints, places the parts, draws the solenoid and 12 V tracks |
| `tools/check_firmware.py` | Compares the board with `NOTE_PINS` and `DRIVERS_AWAKE_PIN` of `../carillon.ino` |
| `tools/route.py` | Routes the remaining tracks on a 0.635 mm grid |
