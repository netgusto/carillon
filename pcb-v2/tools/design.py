"""The carillon board, revision 2, as data: parts, pins and nets.

Revision 2 is the machine as wired since 2026-12-06: each bell on its own ESP32 pin, the STBY
pin of every driver on one ESP32 pin, no shift register and no 3.3 V converter. The board adds
what the hand-wired machine lacks: a resistor between every ESP32 pin and its driver input, a
fuse and a reverse-polarity diode on the 12 V, a divider to measure the 12 V, and a hole for
every unused pin of the ESP32 board.

gen_sch.py draws the schematic from it and gen_pcb.py lays out the board.
Everything that is still an assumption about a module's shape is a constant here.
"""

# ---------------------------------------------------------------- assumptions to check

# ESP32-S3-DevKitC-1 clone: distance between its two pin rows. Measured on the machine's board
# (about 25 mm, so 1 inch; official boards have 22.86 mm). The footprint gets holes for every
# spacing listed here: the row on the GPIO 35-42 side is fixed, the other row is repeated.
ESP32_ROW_SPACINGS = [25.4]

# Red DRV8833 module: distance between its two pin rows (measured at 15.3 mm, so 0.6 inch).
DRV_ROW_SPACING = 15.24

# Red DRV8833 module: the eight pins of each side, from the VM end to the other end, as read
# on the modules of the machine (2026-12-06).
DRV_INPUT_SIDE = ['NC', 'AIN2', 'AIN1', 'STBY', 'BIN1', 'BIN2', 'NC', 'GND']
DRV_OUTPUT_SIDE = ['VM', 'NC', 'GND', 'AO1', 'AO2', 'BO2', 'BO1', 'GND']

# 5 V converter module: four pins at the corners of a rectangle, as measured on the machine's
# module. IN+ and IN- are BUCK_WIDTH apart, OUT+ and OUT- too, BUCK_LENGTH further along.
# IN+ and OUT+ are on the same long edge, IN- and OUT- on the other (read on the module).
BUCK_WIDTH = 7.0
BUCK_LENGTH = 14.8

# ---------------------------------------------------------------- ESP32 board pins

# Top view, antenna up, USB down. Left row from the top, then right row from the top.
ESP32_LEFT = ['3V3', '3V3', 'RST', 'IO4', 'IO5', 'IO6', 'IO7', 'IO15', 'IO16', 'IO17', 'IO18',
              'IO8', 'IO3', 'IO46', 'IO9', 'IO10', 'IO11', 'IO12', 'IO13', 'IO14', '5V', 'GND']
ESP32_RIGHT = ['GND', 'TX', 'RX', 'IO1', 'IO2', 'IO42', 'IO41', 'IO40', 'IO39', 'IO38', 'IO37',
               'IO36', 'IO35', 'IO0', 'IO45', 'IO48', 'IO47', 'IO21', 'IO20', 'IO19', 'GND', 'GND']
# Pin numbers: 1 to 22 down the left row, 23 to 44 down the right row.


def esp_pin(name):
    """Pin numbers carrying this name."""
    names = ESP32_LEFT + ESP32_RIGHT
    return [str(i + 1) for i, n in enumerate(names) if n == name]


# ---------------------------------------------------------------- DRV8833 module pins

# Pin numbers go round the module like a DIP: 1 to 8 down the input side from the VM end,
# 9 to 16 back up the output side, so 16 (VM) faces 1.
DRV_PINS = {}          # number -> name
for i, n in enumerate(DRV_INPUT_SIDE):
    DRV_PINS[str(i + 1)] = n
for i, n in enumerate(DRV_OUTPUT_SIDE):
    DRV_PINS[str(16 - i)] = n


def drv_pin(name):
    return [k for k, v in DRV_PINS.items() if v == name]


# ---------------------------------------------------------------- the circuit

BELLS = ['C4', 'C#4', 'D4', 'D#4', 'E4', 'F4', 'F#4', 'G4', 'G#4', 'A4', 'A#4', 'B4', 'C5']

# The ESP32 pin of each bell, C4 to C5: NOTE_PINS in carillon.ino.
BELL_GPIO = [4, 5, 6, 7, 13, 16, 17, 8, 42, 9, 10, 11, 12]
# The spare channel (S14) has a pin too. The firmware does not use it; like the bell pins it has
# no role at boot, no pull-up at reset and no high pulse at power-up.
SPARE_GPIO = 14
# STBY of every driver, high = awake (DRIVERS_AWAKE_PIN in carillon.ino). R1 holds it low until
# the firmware drives it, so the drivers sleep from power-on, during a reset and while flashing.
STBY_GPIO = 'IO41'

# Solenoid number -> (driver, channel). S14 is the spare channel. On a board the pairing is free:
# this one keeps the solenoid tracks from crossing. It is not the pairing of the hand-wired
# machine (circuit.md), where bells 3, 4, 7 to 10 and 13 sit on other channels.
# Protection resistors. One in series with every bell line, between the ESP32 pin and the driver
# input: when a driver fails and puts 12 V on its input, the pin gets a few mA, not a short.
# R2 to R15 are the lines of S1 to S14, R16 is the STBY line.
SERIES_R = '2k2'
STBY_SERIES_R = '1k'

# 12 V measurement: R17 and R18 divide the 12 V (after the fuse) by 5.5 for an analogue pin,
# C1 steadies it at the pin. 12 V reads 2.16 V, the 3.1 V limit of the input is 17 V.
# Leave R17 out and the pin is free: it has a hole in the expansion zone too.
SENSE_GPIO = 'IO1'
SENSE_R_TOP, SENSE_R_BOTTOM, SENSE_C = '100k', '22k', '100nF'

# Expansion zone J5: one hole per unused pin of the ESP32 board, in two columns beside its right
# pin row. Column 1 repeats the right row, each hole facing its pin; column 2 holds the unused
# pins of the left row and the supplies. (name on the board, column, row 1 to 22, ESP32 pin name)
EXPANSION = [('GND', 1, 1, 'GND'), ('TX', 1, 2, 'TX'), ('RX', 1, 3, 'RX'), ('1', 1, 4, SENSE_GPIO),
             ('2', 1, 5, 'IO2')]
EXPANSION += [(n[2:], 1, 8 + i, n) for i, n in enumerate(
    ['IO40', 'IO39', 'IO38', 'IO37', 'IO36', 'IO35', 'IO0', 'IO45', 'IO48', 'IO47', 'IO21', 'IO20', 'IO19'])]
EXPANSION += [('GND', 1, 21, 'GND'), ('GND', 1, 22, 'GND'),
              ('3V3', 2, 8, '3V3'), ('RST', 2, 9, 'RST'), ('15', 2, 10, 'IO15'), ('18', 2, 11, 'IO18'),
              ('3', 2, 12, 'IO3'), ('46', 2, 13, 'IO46'), ('GND', 2, 14, 'GND'), ('5V', 2, 21, '5V')]


def expansion_net(pin_name):
    """Net of an expansion hole, from the name of the ESP32 pin it repeats."""
    return {'GND': 'GND', '5V': '+5V', SENSE_GPIO: 'VSENSE'}.get(pin_name, pin_name)


SOLENOID_DRIVER = {1: ('D7', 'A'), 2: ('D7', 'B'), 3: ('D6', 'A'), 4: ('D6', 'B'),
                   5: ('D5', 'A'), 6: ('D5', 'B'), 7: ('D4', 'A'), 8: ('D4', 'B'),
                   9: ('D1', 'A'), 10: ('D1', 'B'), 11: ('D2', 'A'), 12: ('D2', 'B'),
                   13: ('D3', 'A'), 14: ('D3', 'B')}

FP = {
    'A1': 'carillon:ESP32-S3-DevKitC-1_Socket',
    'D': 'carillon:DRV8833_Module_Socket',
    'R': 'Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal',
    'CP': 'Capacitor_THT:CP_Radial_D10.0mm_P5.00mm',
    'PS': 'carillon:Buck_Module_4pin',
    'J1': 'Connector_PinHeader_2.54mm:PinHeader_1x14_P2.54mm_Vertical',
    'SCREW': 'TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal',
    'C': 'Capacitor_THT:C_Disc_D4.3mm_W1.9mm_P5.00mm',
    # 5x20 mm fuse holder, pins 22.6 mm apart in 1.5 mm holes: takes the 22.5 and 22.6 mm holders
    'FUSE': 'Fuse:Fuseholder_Cylinder-5x20mm_Stelvio-Kontek_PTF78_Horizontal_Open',
    'DIODE': 'Diode_THT:D_DO-201AD_P15.24mm_Horizontal',
    'J5': 'carillon:ESP32_Expansion',
    'H': 'MountingHole:MountingHole_3.2mm_M3',
}


def build():
    """Return (parts, nets). parts: ref -> dict(lib, value, footprint). nets: name -> [(ref, pin)]."""
    parts = {}
    nets = {}

    def part(ref, lib, value, footprint):
        parts[ref] = dict(lib=lib, value=value, footprint=footprint)

    def net(name, *pins):
        nets.setdefault(name, []).extend(pins)

    # The ESP32 board. Its 3V3 pins feed nothing on this board.
    part('A1', 'carillon:ESP32-S3-DevKitC-1', 'ESP32-S3-DevKitC-1', FP['A1'])
    for p in esp_pin('GND'):
        net('GND', ('A1', p))
    net('+5V', ('A1', esp_pin('5V')[0]))

    # STBY: the ESP32 pin, R16 in series, then the rail of the seven drivers with R1 to ground
    part('R1', 'Device:R', '10k', FP['R'])
    part('R16', 'Device:R', STBY_SERIES_R, FP['R'])
    net('AWAKE', ('A1', esp_pin(STBY_GPIO)[0]), ('R16', '1'))
    net('STBY', ('R16', '2'), ('R1', '1'))
    net('GND', ('R1', '2'))

    for d in range(1, 8):
        ref = f'D{d}'
        part(ref, 'carillon:DRV8833_Module', 'DRV8833 module', FP['D'])
        net('+12V', (ref, drv_pin('VM')[0]))
        for p in drv_pin('GND'):
            net('GND', (ref, p))
        net('GND', (ref, drv_pin('AIN1')[0]), (ref, drv_pin('BIN1')[0]))
        net('STBY', (ref, drv_pin('STBY')[0]))

    part('J1', 'Connector_Generic:Conn_01x14', 'Solenoids', FP['J1'])
    for s in range(1, 15):
        gpio = BELL_GPIO[s - 1] if s <= 13 else SPARE_GPIO
        drv, ch = SOLENOID_DRIVER[s]
        r = f'R{s + 1}'
        part(r, 'Device:R', SERIES_R, FP['R'])
        net(f'G{s}', ('A1', esp_pin(f'IO{gpio}')[0]), (r, '1'))
        net(f'IN{s}', (r, '2'), (drv, drv_pin(f'{ch}IN2')[0]))
        net(f'S{s}', (drv, drv_pin(f'{ch}O2')[0]), ('J1', str(s)))

    part('PS1', 'carillon:Buck_Module', '12V to 5V', FP['PS'])
    net('+12V', ('PS1', '1'))            # IN+
    net('GND', ('PS1', '2'), ('PS1', '4'))  # IN-, OUT-
    net('+5V', ('PS1', '3'))             # OUT+

    # 12 V inlet: screw terminal, fuse, then a diode across the supply. With the 12 V wired
    # backwards the diode conducts and holds the board at -0.5 V until the fuse blows.
    part('J4', 'Connector:Screw_Terminal_01x02', '12V in', FP['SCREW'])
    net('GND', ('J4', '1'))
    net('VIN', ('J4', '2'), ('F1', '1'))
    part('F1', 'Device:Fuse', 'T5A 5x20', FP['FUSE'])
    net('+12V', ('F1', '2'))
    part('D8', 'Device:D_Schottky', '1N5822', FP['DIODE'])
    net('+12V', ('D8', '1'))             # cathode
    net('GND', ('D8', '2'))
    part('J2', 'Connector:Screw_Terminal_01x02', 'Solenoid GND', FP['SCREW'])
    net('GND', ('J2', '1'), ('J2', '2'))
    part('C3', 'Device:C_Polarized', '1000uF 25V', FP['CP'])
    net('+12V', ('C3', '1'))
    net('GND', ('C3', '2'))

    # 12 V measurement
    part('R17', 'Device:R', SENSE_R_TOP, FP['R'])
    part('R18', 'Device:R', SENSE_R_BOTTOM, FP['R'])
    part('C1', 'Device:C', SENSE_C, FP['C'])
    net('+12V', ('R17', '1'))
    net('VSENSE', ('A1', esp_pin(SENSE_GPIO)[0]), ('R17', '2'), ('R18', '1'), ('C1', '1'))
    net('GND', ('R18', '2'), ('C1', '2'))

    # Expansion zone: pin k of J5 is the k-th hole of EXPANSION
    part('J5', 'carillon:ESP32_Expansion', 'Expansion', FP['J5'])
    seen = {'GND', '5V', SENSE_GPIO}
    for k, (_, _, _, pin_name) in enumerate(EXPANSION):
        name = expansion_net(pin_name)
        net(name, ('J5', str(k + 1)))
        if pin_name not in seen:
            seen.add(pin_name)
            net(name, ('A1', esp_pin(pin_name)[0]))

    for h in range(1, 5):
        part(f'H{h}', 'Mechanical:MountingHole', 'M3', FP['H'])
    return parts, nets
