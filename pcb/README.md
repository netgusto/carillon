# Carillon PCB

> **Out of date since 2026-12-06.** This board was drawn for the circuit with two 74HC595 shift registers. The machine now drives each bell from its own ESP32 pin, with the drivers' STBY on GPIO 41 (see [circuit.md](../circuit.md)). The driver footprint also has BO1 and BO2 the wrong way round: the modules read VM, NC, GND, AO1, AO2, BO2, BO1, GND. Do not order it as it is: revision 2, for the direct wiring, is in [../pcb-v2/](../pcb-v2/README.md).

A carrier board for the circuit as it was until 2026-12-05: the ESP32 board, the seven DRV8833 modules and the two 74HC595 plug into sockets, and the wiring between them becomes tracks. Revision 1, **not ordered and not built yet**.

![The board, top side](board.png)

- **Board**: 137.2 x 95.3 mm, two layers, through-hole parts only.
- **Schematic**: [schematic.pdf](schematic.pdf), or `carillon.kicad_sch` in KiCad 10.
- **Checks**: KiCad reports no violation on the schematic (ERC) nor on the board (DRC), no unconnected pad and no difference between the two. The 13 bell paths in the netlist were also compared with the table in circuit.md.

## To check before ordering

The pin spacings below were not measured. Print [board-1to1.pdf](board-1to1.pdf) at 100 % and lay the modules on the paper.

| What | Assumed | Where to change it |
|---|---|---|
| ESP32 board, distance between its two pin rows | Unknown, so the board has holes for both 22.86 mm and 25.4 mm: solder the left socket strip in the column that fits | `ESP32_ROW_SPACINGS` |
| DRV8833 module, distance between its two pin rows | 15.24 mm | `DRV_ROW_SPACING` |
| DRV8833 module, pin order on the output side | VM, NC, GND, AO1, AO2, BO1, BO2, GND, as in the 2024 symbol. If the module reads BO2 before BO1, the B channel of every module would drive the wrong pin | `DRV_OUTPUT_SIDE` |
| 5 V converter | Three pins in a row at 2.54 mm: VIN, GND, VOUT. The real module's pads are not known: wire it to these pins if they do not match | `BUCK_PINS` |
| 12 V barrel jack | A common 5.5 mm jack with three legs (KiCad footprint `BarrelJack_Horizontal`). J4 takes two wires instead | |

All four constants are at the top of `tools/design.py`; see Regenerating.

## What differs from the hand-wired circuit

- **The solenoids stay off until the firmware runs.** R1 holds the output enable (/OE) of both shift registers high from power-on, so their outputs are off, and the resistor networks RN1 and RN2 hold every driver input low. The firmware clears the registers and then pulls /OE low on **GPIO 41** (`SN_OUTPUT_ENABLE` in `carillon.ino`). A reset of the ESP32 releases the pin, and the outputs switch off again. On the hand-wired circuit /OE is at GND and GPIO 41 is not connected, so the same firmware runs on both.
- **One converter instead of two.** The shift registers, R1 and the drivers' STBY pins take 3.3 V from the 3V3 pin of the ESP32 board. /OE then follows the shift registers' supply from the first instant, whichever rail rises first. The 3.3 V converter is not on the board.
- **J1, 14 pins**, one per solenoid in the order S1 to S13 (C4 to C5). Pin 14 is the spare channel of D3, driven by SN2 QF (bit 5), which the firmware does not use.
- **J2, solenoid ground.** The second wire of every solenoid meets on the distributor board. Bring that ground back to J2 with a wire sized for 5 A: it is the return path of every strike.
- **Added parts**: a 100 nF capacitor at each shift register (C1, C2), and a place for a 1000 µF capacitor on the 12 V (C3). C3 is optional: leave it out to keep the supply as it was calibrated.

## Parts

| Reference | Part |
|---|---|
| A1 | 2 socket strips 1x22, 2.54 mm, for the ESP32-S3-DevKitC-1 type board |
| D1 to D7 | 14 socket strips 1x08, for the DRV8833 modules |
| SN1, SN2 | 2 DIP-16 sockets, for the 74HC595 |
| PS1 | Socket strip 1x03, for the 5 V converter |
| J1 | Pin header 1x14, 2.54 mm |
| J2, J4 | 2 screw terminals, 2 pins, 5.08 mm |
| J3 | 12 V barrel jack, centre positive |
| RN1, RN2 | 2 resistor networks 8 x 10 kΩ, SIP-9, one common pin |
| R1 | 10 kΩ |
| C1, C2 | 100 nF ceramic, 2.5 mm |
| C3 | 1000 µF 25 V electrolytic, 10 mm, 5 mm pitch (optional) |
| H1 to H4 | M3 holes |

Tracks: 0.8 mm for each solenoid, 3 mm for the 12 V under the drivers, 0.3 mm for signals. Ground is a filled area on both sides.

## Regenerating

The schematic and the board are written by the scripts in `tools/` from one description, `tools/design.py`. To change a pin order or a spacing, edit it there and run:

```sh
tools/build.sh
```

It rewrites the schematic and the board, routes the board, runs KiCad's two checks (it stops on any violation) and exports the PDFs and the picture. It needs `kicad-cli` from KiCad 10 and, for the board, the Python of the KiCad Flatpak (`tools/kpy`).

**The scripts overwrite `carillon.kicad_sch` and `carillon.kicad_pcb`.** Changes made by hand in KiCad are lost on the next run, so from the first manual edit on, keep working in KiCad only.

| File | What it does |
|---|---|
| `tools/design.py` | Parts, pins and nets; the assumptions above |
| `tools/gen_sch.py` | Draws the schematic, writes the symbol library and the project file |
| `tools/gen_pcb.py` | Writes the footprints, places the parts, draws the solenoid and 12 V tracks |
| `tools/route.py` | Routes the remaining tracks on a 0.635 mm grid |
