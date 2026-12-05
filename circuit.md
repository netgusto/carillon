# Carillon circuit

Signal path for one bell:

```
ESP32 GPIO ──> 74HC595 output ──> DRV8833 input (xIN2) ──> DRV8833 output (xO2) ──> solenoid ──> GND
   3.3 V           (SN1, SN2)        (D1 to D7)                 12 V while on
```

## Board

```
                    S1  S2  S3  S4  S5  S6  S7  S8  S9  S10  S11  S12  S13




                    D1   SN2   SN1  D5

ESP32               D2      D4      D6

                    D3              D7
```

- **ESP32**: ESP32-S3 board (DevKitC-1 type), programmed and powered through its USB port.
- **SN1, SN2**: 74HC595 shift registers.
- **D1 to D7**: red DRV8833 dual H-bridge modules, two channels each (A and B).
- **S1 to S13**: the 13 solenoid connections.

## ESP32 to shift registers

From the firmware (`carillon.ino`):

| Signal        | 595 pin | SN1      | SN2       |
|---------------|---------|----------|-----------|
| Data (SER)    | 14      | GPIO 35  | GPIO 38   |
| Clock (SRCLK) | 11      | GPIO 36  | GPIO 39   |
| Latch (RCLK)  | 12      | GPIO 37  | GPIO 40   |
| Outputs used  |         | QA to QH | QA to QE  |
| Bells         |         | C4 to G4 | G#4 to C5 |

The two registers are not chained: each has its own data, clock and latch lines, and QH' (pin 9) is unused. The firmware shifts the most significant bit first, so bit 0 lands on QA. A high output strikes the bell.

## 74HC595

```
                    74HC595  (DIP-16, top view)

                         +----\_/----+
   C#4      QB  (Q1)  1 -|           |- 16  VCC
   D4       QC  (Q2)  2 -|           |- 15  QA  (Q0)       C4
   D#4      QD  (Q3)  3 -|           |- 14  SER (DS)       data   <- GPIO 35
   E4       QE  (Q4)  4 -|           |- 13  /OE            output enable, low = outputs on
   F4       QF  (Q5)  5 -|           |- 12  RCLK (STCP)    latch  <- GPIO 37
   F#4      QG  (Q6)  6 -|           |- 11  SRCLK (SHCP)   clock  <- GPIO 36
   G4       QH  (Q7)  7 -|           |- 10  /SRCLR (/MR)   clear, low = clear; normally tied to VCC
            GND       8 -|           |-  9  QH' (Q7S)      serial out, for chaining a second 595
                         +-----------+
```

Labels are for SN1. SN2 is the same chip on GPIO 38 (data), 39 (clock) and 40 (latch), with G#4, A4, A#4, B4 and C5 on QA to QE.

Fixed pins, as found on the board (2026-12-05):

- /OE (13) to GND: outputs always enabled.
- /SRCLR (10) to 3.3 V: never cleared.
- VCC (16) to the 3.3 V rail (its own converter), the same level as the ESP32's data, clock and latch lines. In 2024 the Arduino Nano supplied 5 V, with 5 V signals.

## DRV8833 modules

Pin order from the module symbol in the 2024 KiCad schematic:

```
                  +-----------+
            NC  --|           |--  VM     12 V supply +
          AIN2  --|           |--  NC
          AIN1  --|           |--  GND
          STBY  --|           |--  AO1
          BIN1  --|           |--  AO2
          BIN2  --|           |--  BO1
            NC  --|           |--  BO2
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

- **AIN1 and BIN1 are tied to GND**, so only the first two rows can happen. The shift register output on AIN2 (or BIN2) then switches AO2 (or BO2) between off and 12 V: a plain on/off switch, with the coil wired from AO2 (or BO2) to GND (checked: every solenoid's second wire goes to GND). AO1 and BO1 are unused. Grounding the unused input is required: if it were high, xO2 could never reach 12 V.
- **STBY** puts the whole module to sleep when low. It is tied to the 3.3 V rail on every module, so the drivers are always awake. In 2024 the Nano drove it (pin D9).
- **Nothing holds the solenoids off before the firmware runs.** A 74HC595's outputs come up in an undefined state at power-on, and with /OE at GND and STBY at 3.3 V they reach the drivers. The firmware writes zeros at the start of `setup()`, a fraction of a second after power-on: if the 12 V is already there, the solenoids whose outputs came up high pull in until then. Seen on the machine: at boot, solenoids strike once (2026-12-05). In 2024, STBY on a Nano pin could cover this. For the PCB: a resistor holding /OE high (outputs off) or STBY low until the firmware enables them.
- **VM** takes the 12 V supply. The DRV8833 is rated 10.8 V (absolute maximum 11.8 V) and 1.5 A per channel; the supply (13 V measured with no load) and the solenoids (about 1.8 A) are beyond both.

## Solenoids

Driver outputs and bells as found on the machine (2026-12-05). The other two columns follow from them: the firmware sets SN1 QA to strike C4 (and so on, see above), and with xIN1 grounded only xIN2 can switch xO2.

| Solenoid | Driver output | Driver input | Shift register output | Bell |
|----------|---------------|--------------|-----------------------|------|
| S1       | D7.AO2        | D7.AIN2      | SN1 QA (pin 15)       | C4   |
| S2       | D7.BO2        | D7.BIN2      | SN1 QB (pin 1)        | C#4  |
| S3       | D6.AO2        | D6.AIN2      | SN1 QC (pin 2)        | D4   |
| S4       | D6.BO2        | D6.BIN2      | SN1 QD (pin 3)        | D#4  |
| S5       | D5.AO2        | D5.AIN2      | SN1 QE (pin 4)        | E4   |
| S6       | D5.BO2        | D5.BIN2      | SN1 QF (pin 5)        | F4   |
| S7       | D4.AO2        | D4.AIN2      | SN1 QG (pin 6)        | F#4  |
| S8       | D4.BO2        | D4.BIN2      | SN1 QH (pin 7)        | G4   |
| S9       | D1.AO2        | D1.AIN2      | SN2 QA (pin 15)       | G#4  |
| S10      | D1.BO2        | D1.BIN2      | SN2 QB (pin 1)        | A4   |
| S11      | D2.AO2        | D2.AIN2      | SN2 QC (pin 2)        | A#4  |
| S12      | D2.BO2        | D2.BIN2      | SN2 QD (pin 3)        | B4   |
| S13      | D3.AO2        | D3.AIN2      | SN2 QE (pin 4)        | C5   |
| (spare)  | D3.BO1, BO2   |              |                       |      |

## Power

```
AMEGAT PBQ2610 --USB-C--> PD trigger, 12 V --barrel plug--> centre (+) : VM on D1 to D7
                                                                       : converter V1426-1420 --> 5 V rail
                                                                       : converter V1426-1420 --> 3.3 V rail
                                                            sleeve (-) : GND, common with the ESP32 and SN1/SN2
```

- **12 V**: from a USB-C PD power bank, AMEGAT PBQ2610: 140 W (USB PD 3.1), 27,600 mAh (102 Wh), two USB-C ports and one USB-A, 140 W shared across the ports. A power bank gives 5 V until the device asks for more: a USB-C PD trigger (a "PD shim" ending in a DC barrel plug, centre positive) asks it for 12 V. + to VM on every module; - to the common GND. It gives up to 60 W at 12 V, so 5 A. One solenoid draws about 1.8 A: two at once fit within 5 A, three (about 5.4 A) slightly exceed it for the length of a pulse.
- **5 V and 3.3 V rails**: made from the 12 V by two step-down (buck) converter modules marked V1426-1420, sold on AliExpress as "DC-DC Buck Power Supply Module 5V-30V To 3.3V 5V 9V 12V 3A" (brand Shunmaii), one fixed at 3.3 V and one at 5 V. Seller's specs: input 5 to 30 V (preferably below 28 V), 3 A maximum (1.6 to 1.8 A without a heat sink), up to 96 % efficiency, ripple under 30 mV, output within ±0.1 V. The shift registers' VCC and /SRCLR are on the 3.3 V rail, straight from its converter, not on the ESP32 board's 3V3 pin, and so are the drivers' STBY pins.
- **ESP32**: from the 5 V rail, on its 5V pin, which feeds the board's own 3.3 V regulator. Espressif's guide for this board lists USB, the 5V pin and the 3V3 pin as mutually exclusive ways to power it: when the USB port is plugged into a computer to flash it, the computer's 5 V and the 5 V rail meet on the board.
- **Common ground**: the 12 V minus, the ESP32 GND and the shift registers' GND must be joined. A missing link once left the shift registers at 2.3 V and silenced two bells.
