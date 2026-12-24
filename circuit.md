# Carillon circuit

Signal path for one bell:

```
ESP32 GPIO ──> DRV8833 input (xIN2) ──> DRV8833 output (xO2) ──> solenoid ──> GND
   3.3 V           (D1 to D7)                12 V while on
```

The machine was rewired this way on 2026-12-05 and 2026-12-06. Until then two 74HC595 shift registers sat between the ESP32 and the drivers; see [Before the rewiring](#before-the-rewiring). The whole wiring was redone on 2026-12-06, one bell at a time.

## Board

```
                    S1  S2  S3  S4  S5  S6  S7  S8  S9  S10  S11  S12  S13




                    D1              D5

ESP32               D2      D4      D6

                    D3              D7
```

- **ESP32**: ESP32-S3 board (DevKitC-1 type), programmed through its USB port.
- **D1 to D7**: red DRV8833 dual H-bridge modules, two channels each (A and B).
- **S1 to S13**: the 13 solenoid connections.
- The two 74HC595 between D1 and D5 are no longer connected to anything.

## ESP32 pins

From the firmware (`NOTE_PINS` and `DRIVERS_AWAKE_PIN` in `carillon.ino`):

| Bell | C4 | C#4 | D4 | D#4 | E4 | F4 | F#4 | G4 | G#4 | A4 | A#4 | B4 | C5 |
|------|----|-----|----|-----|----|----|-----|----|-----|----|-----|----|----|
| GPIO | 14 | 5   | 6  | 7   | 13 | 16 | 17  | 8  | 42  | 9  | 10  | 11 | 12 |

GPIO 41 drives the STBY pin of every driver module (high = awake).

**GPIO 4 must stay unconnected on the current ESP32 board.** C4 was on GPIO 4 until 2026-12-15. That evening the board started restarting about every 0.6 s, even with nothing wired to it. A test of each pin on the bare board found GPIO 4 stuck high (it reads 1 with its pull-down on); every other bell pin, GPIO 41, 11 free pins and the WiFi tested good. Driving GPIO 4 low is what restarted the board, so the firmware no longer uses it: C4 is on GPIO 14, on the same driver input. A wire from GPIO 4 to a driver input would hold that solenoid on. It happened about five minutes into playing on a switching power supply with the volume on soft, where the machine had been on the power bank with the volume on light; D7, the module on that pin, is the suspect but was not proven faulty.

A high level on a bell's pin strikes the bell. These pins were chosen from the ESP32-S3 datasheet (v2.2, tables 2-1 and 2-2): none sets the boot mode, has a pull-up at reset or gives a high pulse at power-up. For more outputs, the free pins of the same kind are GPIO 1, 2, 21, 35 to 38, 40 and 47. GPIO 15 carried E4 until 2026-12-06, when it stopped driving its bell (both wires and the driver channel tested good by swapping); E4 moved to GPIO 13. To keep off solenoid drivers: 18 (high pulse at power-up), 39 (pull-up at reset), 48 (the board's RGB LED on some boards), 0, 3, 45 and 46 (boot mode), 19 and 20 (USB), 43 and 44 (serial port).

## DRV8833 modules

Pin order as printed on the modules (photo of 2026-12-06), VM corner at the top right:

```
                  +-----------+
            NC  --|           |--  VM     12 V supply +
          AIN2  --|           |--  NC
          AIN1  --|           |--  GND
          STBY  --|           |--  AO1
          BIN1  --|           |--  AO2
          BIN2  --|           |--  BO2
            NC  --|           |--  BO1
           GND  --|           |--  GND
                  +-----------+
```

Each channel is an H-bridge, made to drive a motor both ways. A solenoid only pulls one way, so each bell uses half of a channel:

| xIN1 | xIN2 | xO1  | xO2         |
|------|------|------|-------------|
| low  | low  | off  | off         |
| low  | high | 0 V  | 12 V        |
| high | low  | 12 V | 0 V         |
| high | high | 0 V  | 0 V (brake) |

- **AIN1 and BIN1 must be low**, so that only the first two rows can happen: tie them to GND. The ESP32 pin on AIN2 (or BIN2) then switches AO2 (or BO2) between off and 12 V: a plain on/off switch, with the coil wired from AO2 (or BO2) to GND. AO1 and BO1 are unused. The two outputs of one channel can never be at 12 V together, which is why a channel drives one bell and not two.
- **STBY** puts the whole module to sleep when low: its outputs are off whatever its inputs do. The STBY pins of all the modules are joined on one rail, with a 10 kΩ resistor from the rail to GND and the rail on GPIO 41. The resistor keeps the drivers asleep from power-on, during a reset and while the ESP32 is being flashed; the firmware raises GPIO 41 in `setup()`, once every bell pin is low.
- **Never tie STBY high permanently.** Until the firmware runs, nothing drives the bell pins, and a driver that is awake with a floating input can switch its solenoid on. On 2026-12-06 a module wired alone with STBY on 3.3 V burned while the ESP32 was booting. With all seven modules wired that way (2026-12-05), the bells only rang at every start.
- **VM** takes the 12 V supply. The DRV8833 is rated 10.8 V (absolute maximum 11.8 V) and 1.5 A per channel; the supply (13 V measured with no load) and the solenoids (about 1.8 A) are beyond both. It has stood weeks of 8 ms strikes; the one module that burned was awake with a floating input (see STBY above).

## Solenoids

| Solenoid | Bell | GPIO | Driver input | Driver output |
|----------|------|------|--------------|---------------|
| S1       | C4   | 14   | D7.AIN2      | D7.AO2        |
| S2       | C#4  | 5    | D7.BIN2      | D7.BO2        |
| S3       | D4   | 6    | D4.AIN2      | D4.AO2        |
| S4       | D#4  | 7    | D6.BIN2      | D6.BO2        |
| S5       | E4   | 13   | D5.AIN2      | D5.AO2        |
| S6       | F4   | 16   | D5.BIN2      | D5.BO2        |
| S7       | F#4  | 17   | D3.AIN2      | D3.AO2        |
| S8       | G4   | 8    | D3.BIN2      | D3.BO2        |
| S9       | G#4  | 42   | D1.BIN2      | D1.BO2        |
| S10      | A4   | 9    | D1.AIN2      | D1.AO2        |
| S11      | A#4  | 10   | D2.AIN2      | D2.AO2        |
| S12      | B4   | 11   | D2.BIN2      | D2.BO2        |
| S13      | C5   | 12   | D6.AIN2      | D6.AO2        |
| (spare)  |      |      | D4.BIN2      | D4.BO2        |

GPIO 41 goes to the STBY rail (every module's STBY, 10 kΩ to GND).

The module D1 was replaced on 2026-12-13: the A channel of the old one was dead (found by swapping its input wires, then its output wires, with the B channel). G#4 and A4 exchanged channels during that test and stayed that way. The ESP32 board was replaced the same day by an identical one; the first stopped starting on 2026-12-06 during the rewiring, cause not found.

Every solenoid's second wire goes to GND. Any channel can take any bell: the firmware only knows the GPIO of each bell. The module D4, alone in the middle of the board, has one bell (the note D4).

## Power

```
AMEGAT PBQ2610 --USB-C--> PD trigger, 12 V --barrel plug--> centre (+) : VM on D1 to D7
                                                                       : converter V1426-1420 --> 5 V --> ESP32 5V pin
                                                            sleeve (-) : GND, common with the ESP32 and the drivers
```

- **12 V**: from a USB-C PD power bank, AMEGAT PBQ2610: 140 W (USB PD 3.1), 27,600 mAh (102 Wh), two USB-C ports and one USB-A, 140 W shared across the ports. A power bank gives 5 V until the device asks for more: a USB-C PD trigger (a "PD shim" ending in a DC barrel plug, centre positive) asks it for 12 V. + to VM on every module; - to the common GND. It gives up to 60 W at 12 V, so 5 A. One solenoid draws about 1.8 A: two at once fit within 5 A, three (about 5.4 A) slightly exceed it for the length of a pulse.
- **5 V**: made from the 12 V by a step-down (buck) converter module marked V1426-1420, sold on AliExpress as "DC-DC Buck Power Supply Module 5V-30V To 3.3V 5V 9V 12V 3A" (brand Shunmaii). Seller's specs: input 5 to 30 V (preferably below 28 V), 3 A maximum (1.6 to 1.8 A without a heat sink), up to 96 % efficiency, ripple under 30 mV, output within ±0.1 V. A second module of the same kind, fixed at 3.3 V, fed the shift registers and STBY until the rewiring; nothing needs a 3.3 V rail any more.
- **ESP32**: from the 5 V rail, on its 5V pin, which feeds the board's own 3.3 V regulator. Espressif's guide for this board lists USB, the 5V pin and the 3V3 pin as mutually exclusive ways to power it: when the USB port is plugged into a computer to flash it, the computer's 5 V and the 5 V rail meet on the board.
- **Common ground**: the 12 V minus, the converter's output minus, the ESP32 GND and the drivers' GND must be joined. A missing link silenced two bells in November 2026. On 2026-12-05, pulling the shift registers' wires also cut the ESP32 off from the 5 V rail (it only started on USB); which wire did it was not identified, a ground running through the registers' wiring being the likely one.
- **With nothing drawing from the 12 V, the power bank pulses.** Seen on 2026-12-05 while the ESP32 ran from USB only: about 10 W for an instant, roughly once a second, then 0. Probably the power bank switching its output off and on for lack of load; not checked.

## WiFi

The firmware sets the transmit power to 8.5 dBm (`web.ino`). At the default 20 dBm, once 13 wires were plugged into the ESP32's header (2026-12-05), the board heard the home network at -60 dBm but could not join it, or joined and lost 75 to 95 % of the packets; at 8.5 dBm it joined within two seconds. A fresh radio calibration changed nothing. The cause was not found: the wires next to the antenna are the first suspect, so lead them away from the antenna end of the board.

## Before the rewiring

Until 2026-12-05, and for the calibration of 2026-11-29, the ESP32 drove two 74HC595 shift registers (SN1 on GPIO 35, 36 and 37 for data, clock and latch, with C4 to G4 on QA to QH; SN2 on GPIO 38, 39 and 40, with G#4 to C5 on QA to QE), and each register output went to a driver's xIN2. The registers ran on a 3.3 V rail from its own converter, with /OE at GND and /SRCLR at 3.3 V, and STBY was on the same rail. A 74HC595's outputs come up in an undefined state at power-on, so some solenoids struck once at every start. F#4 and G4 were then on D4 and C5 on D3. The last commit with that firmware is `fd85d1a`.

## PCB

A carrier board for this circuit is drawn in [pcb-v2/](pcb-v2/README.md) (KiCad schematic and board, ordered on 2026-12-14, not assembled): same ESP32 pin per bell except C4, drawn on GPIO 4, STBY on GPIO 41, no shift register, no 3.3 V converter. It adds a protection resistor on every line to the drivers, a fuse, a 12 V measurement and holes for the unused ESP32 pins. Its pairing of bells and driver channels is its own, chosen so that the solenoid tracks do not cross. The earlier board in [pcb/](pcb/README.md) was drawn for the circuit with shift registers and has BO1 and BO2 the wrong way round.
