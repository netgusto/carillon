#!/usr/bin/env python3
"""Check carillon.kicad_pcb against the firmware: every bell of NOTE_PINS in ../carillon.ino must
go from its ESP32 pin, through one protection resistor, to the xIN2 input of a driver channel
whose xIN1 is grounded and whose xO2 output is the bell's pin of J1; and DRIVERS_AWAKE_PIN must
reach the STBY pin of every driver through one resistor.

Run it with the Python of KiCad, from the pcb folder:   tools/kpy tools/check_firmware.py
(another sketch file can be given as an argument)
"""
import os
import re
import sys

import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import design

OUT = os.path.dirname(HERE)
src = open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(OUT, '..', 'carillon.ino')).read()
pins = [int(x) for x in re.search(r'NOTE_PINS\[13\]\s*=\s*\{([^}]*)\}', src).group(1).split(',')]
awake = int(re.search(r'DRIVERS_AWAKE_PIN\s*=\s*(\d+)', src).group(1))

board = pcbnew.LoadBoard(os.path.join(OUT, 'carillon.kicad_pcb'))
net = {(f.GetReference(), p.GetNumber()): p.GetNetname() for f in board.GetFootprints() for p in f.Pads()}
value = {f.GetReference(): f.GetValue() for f in board.GetFootprints()}
resistors = [r for r in value if re.fullmatch(r'R\d+', r)]


def through_resistor(name):
    """(resistor, net on its other side) for the one resistor with a pad on this net."""
    found = [(r, net[(r, '2' if k == '1' else '1')]) for r in resistors for k in '12' if net[(r, k)] == name]
    return found[0] if len(found) == 1 else (None, None)


def esp(gpio):
    return net[('A1', design.esp_pin(f'IO{gpio}')[0])]


bad = 0
assert len(pins) == len(design.BELLS)
for i, gpio in enumerate(pins):
    s = i + 1
    drv, ch = design.SOLENOID_DRIVER[s]
    r, line = through_resistor(esp(gpio))
    ok = (r is not None and value[r] == design.SERIES_R
          and line == net[(drv, design.drv_pin(f'{ch}IN2')[0])]
          and net[(drv, design.drv_pin(f'{ch}IN1')[0])] == 'GND'
          and net[(drv, design.drv_pin(f'{ch}O2')[0])] == net[('J1', str(s))] != ''
          and len({esp(gpio), line, net[('J1', str(s))], 'GND', '+12V'}) == 5)
    bad += not ok
    print(f'{design.BELLS[i]:4s} GPIO {gpio:2d} > {r} {value.get(r)} > {drv} {ch}IN2 > {ch}O2 > J1 pin {s:2d}  '
          + ('ok' if ok else 'WRONG'))
r, rail = through_resistor(esp(awake))
ok = (r is not None and value[r] == design.STBY_SERIES_R
      and all(net[(f'D{k}', design.drv_pin('STBY')[0])] == rail for k in range(1, 8))
      and any(value[x] == '10k' and {net[(x, '1')], net[(x, '2')]} == {rail, 'GND'} for x in resistors))
bad += not ok
print(f'STBY GPIO {awake} > {r} {value.get(r)} > STBY of D1 to D7, 10k to GND  ' + ('ok' if ok else 'WRONG'))
if bad:
    sys.exit(f'{bad} line(s) of the board do not match carillon.ino')
print('board matches carillon.ino')
