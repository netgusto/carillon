"""The carillon board as data: parts, pins and nets.

gen_sch.py draws the schematic from it and gen_pcb.py lays out the board.
Everything that is still an assumption about a module's shape is a constant here.
"""

# ---------------------------------------------------------------- assumptions to check

# ESP32-S3-DevKitC-1 clone: distance between its two pin rows. Official boards have 22.86 mm,
# many clones 25.4 mm. The footprint has holes for every spacing listed here: the row on the
# GPIO 35-42 side is fixed, the other row is repeated.
ESP32_ROW_SPACINGS = [22.86, 25.4]

# Red DRV8833 module: distance between its two pin rows.
DRV_ROW_SPACING = 15.24

# Red DRV8833 module: the eight pins of each side, from the VM end to the other end.
DRV_INPUT_SIDE = ['NC', 'AIN2', 'AIN1', 'STBY', 'BIN1', 'BIN2', 'NC', 'GND']
DRV_OUTPUT_SIDE = ['VM', 'NC', 'GND', 'AO1', 'AO2', 'BO1', 'BO2', 'GND']

# 5 V converter module: a row of three pins at 2.54 mm.
BUCK_PINS = ['VIN', 'GND', 'VOUT']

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

# Solenoid number -> (driver, channel), as found on the machine. S14 is the spare channel.
SOLENOID_DRIVER = {1: ('D7', 'A'), 2: ('D7', 'B'), 3: ('D6', 'A'), 4: ('D6', 'B'),
                   5: ('D5', 'A'), 6: ('D5', 'B'), 7: ('D4', 'A'), 8: ('D4', 'B'),
                   9: ('D1', 'A'), 10: ('D1', 'B'), 11: ('D2', 'A'), 12: ('D2', 'B'),
                   13: ('D3', 'A'), 14: ('D3', 'B')}

SR_OUT_PINS = {'QA': '15', 'QB': '1', 'QC': '2', 'QD': '3', 'QE': '4', 'QF': '5', 'QG': '6', 'QH': '7'}
Q = ['QA', 'QB', 'QC', 'QD', 'QE', 'QF', 'QG', 'QH']

# GPIO that enables the shift register outputs (low = on). R1 holds it high until the firmware
# drives it, so the outputs are off from power-on. Not one of the pins that glitch at reset.
OE_GPIO = 'IO41'

FP = {
    'A1': 'carillon:ESP32-S3-DevKitC-1_Socket',
    'SN': 'Package_DIP:DIP-16_W7.62mm_Socket',
    'D': 'carillon:DRV8833_Module_Socket',
    'RN': 'Resistor_THT:R_Array_SIP9',
    'R': 'Resistor_THT:R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal',
    'C': 'Capacitor_THT:C_Disc_D3.0mm_W1.6mm_P2.50mm',
    'CP': 'Capacitor_THT:CP_Radial_D10.0mm_P5.00mm',
    'PS': 'carillon:Buck_Module_1x03',
    'J1': 'Connector_PinHeader_2.54mm:PinHeader_1x14_P2.54mm_Vertical',
    'SCREW': 'TerminalBlock_Phoenix:TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal',
    'JACK': 'Connector_BarrelJack:BarrelJack_Horizontal',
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

    part('A1', 'carillon:ESP32-S3-DevKitC-1', 'ESP32-S3-DevKitC-1', FP['A1'])
    for p in esp_pin('3V3'):
        net('+3V3', ('A1', p))
    for p in esp_pin('GND'):
        net('GND', ('A1', p))
    net('+5V', ('A1', esp_pin('5V')[0]))

    sr_gpio = {'SN1': ('IO35', 'IO36', 'IO37'), 'SN2': ('IO38', 'IO39', 'IO40')}
    for i, sn in enumerate(('SN1', 'SN2')):
        part(sn, '74xx:74HC595', '74HC595', FP['SN'])
        data, clock, latch = sr_gpio[sn]
        net(f'{sn}_DATA', ('A1', esp_pin(data)[0]), (sn, '14'))
        net(f'{sn}_CLK', ('A1', esp_pin(clock)[0]), (sn, '11'))
        net(f'{sn}_LATCH', ('A1', esp_pin(latch)[0]), (sn, '12'))
        net('~{OE}', (sn, '13'))
        net('+3V3', (sn, '16'), (sn, '10'))
        net('GND', (sn, '8'))
        c = f'C{i + 1}'
        part(c, 'Device:C', '100nF', FP['C'])
        net('+3V3', (c, '1'))
        net('GND', (c, '2'))
        rn = f'RN{i + 1}'
        part(rn, 'Device:R_Network08', '10k', FP['RN'])
        net('GND', (rn, '1'))

    part('R1', 'Device:R', '10k', FP['R'])
    net('+3V3', ('R1', '1'))
    net('~{OE}', ('R1', '2'), ('A1', esp_pin(OE_GPIO)[0]))

    for d in range(1, 8):
        ref = f'D{d}'
        part(ref, 'carillon:DRV8833_Module', 'DRV8833 module', FP['D'])
        net('+12V', (ref, drv_pin('VM')[0]))
        for p in drv_pin('GND'):
            net('GND', (ref, p))
        net('GND', (ref, drv_pin('AIN1')[0]), (ref, drv_pin('BIN1')[0]))
        net('+3V3', (ref, drv_pin('STBY')[0]))

    part('J1', 'Connector_Generic:Conn_01x14', 'Solenoids', FP['J1'])
    for s in range(1, 15):
        sn, bit = ('SN1', s - 1) if s <= 8 else ('SN2', s - 9)
        rn = 'RN1' if s <= 8 else 'RN2'
        drv, ch = SOLENOID_DRIVER[s]
        net(f'IN{s}', (sn, SR_OUT_PINS[Q[bit]]), (drv, drv_pin(f'{ch}IN2')[0]), (rn, str(bit + 2)))
        net(f'S{s}', (drv, drv_pin(f'{ch}O2')[0]), ('J1', str(s)))

    part('PS1', 'carillon:Buck_Module', '12V to 5V', FP['PS'])
    net('+12V', ('PS1', '1'))
    net('GND', ('PS1', '2'))
    net('+5V', ('PS1', '3'))

    part('J3', 'Connector:Barrel_Jack_Switch', '12V in', FP['JACK'])
    net('+12V', ('J3', '1'))
    net('GND', ('J3', '2'), ('J3', '3'))
    part('J4', 'Connector:Screw_Terminal_01x02', '12V in', FP['SCREW'])
    net('GND', ('J4', '1'))
    net('+12V', ('J4', '2'))
    part('J2', 'Connector:Screw_Terminal_01x02', 'Solenoid GND', FP['SCREW'])
    net('GND', ('J2', '1'), ('J2', '2'))
    part('C3', 'Device:C_Polarized', '1000uF 25V', FP['CP'])
    net('+12V', ('C3', '1'))
    net('GND', ('C3', '2'))

    for h in range(1, 5):
        part(f'H{h}', 'Mechanical:MountingHole', 'M3', FP['H'])
    return parts, nets
