#!/usr/bin/env python3
"""Write carillon.kicad_sym (the project's own symbols) and carillon.kicad_sch from design.py.

Every pin gets a short wire ending in a net label or a power symbol, so the drawing has no long
wires: read a connection by matching label names.

    python3 tools/gen_sch.py            (from the pcb folder)
"""
import json
import math
import os
import subprocess
import sys
import uuid

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import design
from sexpr import Sym, parse, dump, find, find_all

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.dirname(HERE)
NS = uuid.UUID('6f1d2c1e-0a61-4c5e-9a57-ca1110200000')
POWER = ('GND', '+12V', '+5V')
# justification that makes a sideways power symbol's name grow away from it: (rotation, direction).
# A symbol turned by 90 degrees mirrors the justification of its fields.
JUSTIFY = {(90, -1): 'left', (270, -1): 'right', (90, 1): 'right', (270, 1): 'left'}


def uid(*key):
    """A stable UUID per item, so regenerating keeps the links between schematic and board."""
    return str(uuid.uuid5(NS, '/'.join(str(k) for k in key)))


ROOT_UUID = uid('root')


def symbol_dir():
    d = os.environ.get('KICAD_SYMBOL_DIR')
    if d:
        return d
    loc = subprocess.run(['flatpak', 'info', '--show-location', 'org.kicad.KiCad.Library.Symbols'],
                         capture_output=True, text=True, check=True).stdout.strip()
    return os.path.join(loc, 'files', 'symbols')


# ---------------------------------------------------------------- symbols of this project

def S(*a):
    return [Sym(a[0])] + list(a[1:])


def font(size=1.27):
    return S('effects', S('font', S('size', size, size)))


def prop(name, value, x=0, y=0, hide=False):
    p = S('property', name, value, S('at', x, y, 0))
    if hide:
        p.append(S('hide', Sym('yes')))
    p.append(font())
    return p


def box_symbol(name, ref, footprint, descr, half_w, top, bottom, pins):
    """pins: (number, name, type, x, y, angle)."""
    body = S('symbol', f'{name}_0_1',
             S('rectangle', S('start', -half_w, top), S('end', half_w, bottom),
               S('stroke', S('width', 0.254), S('type', Sym('default'))),
               S('fill', S('type', Sym('background')))))
    unit = S('symbol', f'{name}_1_1')
    for number, pname, ptype, x, y, angle in pins:
        unit.append(S('pin', Sym(ptype), Sym('line'), S('at', x, y, angle), S('length', 2.54),
                      S('name', pname, font()), S('number', number, font())))
    return S('symbol', name,
             S('exclude_from_sim', Sym('no')), S('in_bom', Sym('yes')), S('on_board', Sym('yes')),
             prop('Reference', ref, 0, top + 2.54),
             prop('Value', name, 0, bottom - 2.54),
             prop('Footprint', footprint, 0, 0, hide=True),
             prop('Datasheet', '', 0, 0, hide=True),
             prop('Description', descr, 0, 0, hide=True),
             body, unit)


def esp32_symbol():
    pins = []
    seen_3v3 = False
    for side, names in ((0, design.ESP32_LEFT), (1, design.ESP32_RIGHT)):
        for i, n in enumerate(names):
            if n == '3V3':
                ptype = 'passive' if seen_3v3 else 'power_out'
                seen_3v3 = True
            elif n in ('GND', '5V'):
                ptype = 'power_in'
            elif n == 'RST':
                ptype = 'input'
            else:
                ptype = 'bidirectional'
            x = -17.78 if side == 0 else 17.78
            pins.append((str(side * 22 + i + 1), n, ptype, x, 26.67 - 2.54 * i, 0 if side == 0 else 180))
    return box_symbol('ESP32-S3-DevKitC-1', 'A', design.FP['A1'],
                      'ESP32-S3-DevKitC-1 type board on two socket strips. Top view, antenna up.',
                      15.24, 29.21, -29.21, pins)


def drv_symbol():
    pins = []
    for number, n in design.DRV_PINS.items():
        k = int(number)
        if n == 'NC':
            ptype = 'no_connect'
        elif n in ('VM', 'GND'):
            ptype = 'power_in'
        elif n[1] == 'O':
            ptype = 'output'
        else:
            ptype = 'input'
        if k <= 8:
            pins.append((number, n, ptype, -10.16, 8.89 - 2.54 * (k - 1), 0))
        else:
            pins.append((number, n, ptype, 10.16, 8.89 - 2.54 * (16 - k), 180))
    return box_symbol('DRV8833_Module', 'D', design.FP['D'],
                      'Red DRV8833 dual H-bridge module (TB6612-style pin order) on two socket strips.',
                      7.62, 11.43, -11.43, pins)


def buck_symbol():
    return box_symbol('Buck_Module', 'PS', design.FP['PS'],
                      'Fixed-output step-down converter module, four pins.',
                      7.62, 5.08, -5.08,
                      [('1', 'IN+', 'power_in', -10.16, 2.54, 0),
                       ('3', 'OUT+', 'power_out', 10.16, 2.54, 180),
                       ('2', 'IN-', 'power_in', -2.54, -7.62, 90),
                       ('4', 'OUT-', 'power_in', 2.54, -7.62, 90)])


def expansion_symbol():
    """The expansion zone: column 1 on the left of the box, column 2 on the right."""
    pins = []
    left = [(k, e) for k, e in enumerate(design.EXPANSION) if e[1] == 1]
    right = [(k, e) for k, e in enumerate(design.EXPANSION) if e[1] == 2]
    for side, group in ((0, left), (1, right)):
        for i, (k, (name, _, _, _)) in enumerate(group):
            pins.append((str(k + 1), name, 'passive', -10.16 if side == 0 else 10.16,
                         24.13 - 2.54 * i, 0 if side == 0 else 180))
    return box_symbol('ESP32_Expansion', 'J', design.FP['J5'],
                      'Holes for the unused pins of the ESP32 board, to solder pin headers.',
                      7.62, 26.67, -26.67, pins)


# ---------------------------------------------------------------- the drawing

class Sheet:
    def __init__(self):
        self.libs = {}       # lib_id -> symbol tree, renamed
        self.pins = {}       # lib_id -> {number: (x, y, angle)}
        self.items = []
        self.placed = {}     # ref -> (lib_id, x, y, rot)
        self.npower = 0
        self.nwire = 0
        self.used = set()    # (ref, pin) connected or flagged
        own = {'ESP32-S3-DevKitC-1': esp32_symbol(), 'DRV8833_Module': drv_symbol(),
               'Buck_Module': buck_symbol(), 'ESP32_Expansion': expansion_symbol()}
        self.own = own
        self.stock = {}

    def lib(self, lib_id):
        if lib_id in self.libs:
            return
        libname, name = lib_id.split(':')
        if libname == 'carillon':
            tree = parse(dump(self.own[name]))
        else:
            if libname not in self.stock:
                self.stock[libname] = parse(open(os.path.join(symbol_dir(), libname + '.kicad_sym')).read())
            tree = next(s for s in find_all(self.stock[libname], 'symbol') if s[1] == name)
            assert find(tree, 'extends') is None, lib_id
            tree = parse(dump(tree))
        pins = {}
        for sub in find_all(tree, 'symbol'):
            if sub[1].endswith('_2'):
                continue
            for p in find_all(sub, 'pin'):
                at = find(p, 'at')
                pins[find(p, 'number')[1]] = (float(at[1]), float(at[2]), int(float(at[3])))
        tree[1] = lib_id
        self.libs[lib_id] = tree
        self.pins[lib_id] = pins

    # -- geometry
    def pin(self, ref, number):
        """Connection point of a pin on the sheet, and the direction pointing away from the body."""
        lib_id, sx, sy, rot = self.placed[ref]
        px, py, angle = self.pins[lib_id][number]
        r = math.radians(rot)
        x = px * math.cos(r) - py * math.sin(r)
        y = px * math.sin(r) + py * math.cos(r)
        a = math.radians(angle + rot)
        dx, dy = -math.cos(a), -math.sin(a)
        return (round(sx + x, 4), round(sy - y, 4)), (round(dx), round(-dy))

    # -- items
    def place(self, ref, lib_id, x, y, value, footprint='', rot=0, ref_at=None, value_at=None, hide_value=False):
        self.lib(lib_id)
        self.placed[ref] = (lib_id, x, y, rot)
        power = lib_id.startswith('power:')
        ys = [p[1] for p in self.pins[lib_id].values()] or [0]
        top = y - max(ys) - 2.54
        bottom = y - min(ys) + 2.54
        rx, ry = ref_at or (x, top - 1.27)
        vx, vy = value_at or (x, bottom + 1.27)
        s = S('symbol', S('lib_id', lib_id), S('at', x, y, rot), S('unit', 1),
              S('exclude_from_sim', Sym('no')), S('in_bom', Sym('no' if power or ref[0] == 'H' else 'yes')),
              S('on_board', Sym('yes')), S('dnp', Sym('no')), S('uuid', uid('sym', ref)))
        pr = S('property', 'Reference', ref, S('at', rx, ry, 0))
        if power:
            pr.append(S('hide', Sym('yes')))
        pr.append(font())
        pv = S('property', 'Value', value, S('at', vx, vy, 0))
        if hide_value:
            pv.append(S('hide', Sym('yes')))
        pv.append(font())
        s += [pr, pv,
              S('property', 'Footprint', footprint, S('at', x, y, 0), S('hide', Sym('yes')), font()),
              S('property', 'Datasheet', '', S('at', x, y, 0), S('hide', Sym('yes')), font())]
        for number in self.pins[lib_id]:
            s.append(S('pin', number, S('uuid', uid('pin', ref, number))))
        s.append(S('instances', S('project', 'carillon',
                                  S('path', '/' + ROOT_UUID, S('reference', ref), S('unit', 1)))))
        self.items.append(s)

    def wire(self, a, b):
        self.nwire += 1
        self.items.append(S('wire', S('pts', S('xy', a[0], a[1]), S('xy', b[0], b[1])),
                            S('stroke', S('width', 0), S('type', Sym('default'))),
                            S('uuid', uid('wire', self.nwire))))

    def label(self, name, at, d):
        angle = {(1, 0): 0, (-1, 0): 180, (0, -1): 90, (0, 1): 270}[d]
        just = 'left' if d in ((1, 0), (0, -1)) else 'right'
        self.nwire += 1
        self.items.append(S('label', name, S('at', at[0], at[1], angle),
                            S('effects', S('font', S('size', 1.27, 1.27)), S('justify', Sym(just), Sym('bottom'))),
                            S('uuid', uid('label', self.nwire))))

    def power(self, name, at, d):
        """A power symbol pointing along d (the direction the wire arrives from the pin)."""
        self.npower += 1
        up_first = name != 'GND'
        # rotation that turns the symbol's own direction (up for supplies, down for GND) into d
        rot = {(0, -1): 0, (-1, 0): 90, (0, 1): 180, (1, 0): 270}[d]
        if not up_first:
            rot = (rot + 180) % 360
        ref = f'#PWR{self.npower:03d}'
        self.lib('power:' + name)
        if d[0]:
            self.place(ref, 'power:' + name, at[0], at[1], name, rot=rot, value_at=(at[0] + d[0] * 3.175, at[1]))
            v = find_all(self.items[-1], 'property')[1]
            # a field turns with its symbol: 90 here brings the text back to horizontal
            find(v, 'at')[3] = 90
            find(v, 'effects').append(S('justify', Sym(JUSTIFY[(rot, d[0])])))
        else:
            self.place(ref, 'power:' + name, at[0], at[1], name, rot=rot, value_at=(at[0], at[1] + d[1] * 4.445))

    def connect(self, ref, number, net, stub=2.54):
        (x, y), d = self.pin(ref, number)
        end = (round(x + d[0] * stub, 4), round(y + d[1] * stub, 4))
        self.wire((x, y), end)
        if net in POWER:
            self.power(net, end, d)
        else:
            self.label(net, end, d)
        self.used.add((ref, number))

    def no_connect(self, ref, number):
        (x, y), _ = self.pin(ref, number)
        self.items.append(S('no_connect', S('at', x, y), S('uuid', uid('nc', ref, number))))
        self.used.add((ref, number))

    def text(self, s, x, y, size=1.27, bold=False):
        f = S('font', S('size', size, size))
        if bold:
            f.append(S('bold', Sym('yes')))
        self.nwire += 1
        self.items.append(S('text', s, S('exclude_from_sim', Sym('no')), S('at', x, y, 0),
                            S('effects', f, S('justify', Sym('left'), Sym('top'))),
                            S('uuid', uid('text', self.nwire))))

    def flag(self, net, x, y):
        """A PWR_FLAG on a power net: tells the electrical check that the net has a source."""
        self.wire((x, y), (x + 12.7, y))
        self.power(net, (x, y), (0, 1) if net == 'GND' else (0, -1))
        self.npower += 1
        self.lib('power:PWR_FLAG')
        self.place(f'#FLG{self.npower:03d}', 'power:PWR_FLAG', x + 12.7, y, 'PWR_FLAG',
                   value_at=(x + 12.7, y - 5.08))


def netclass(name, clearance, track, via, drill):
    return {'bus_width': 12, 'clearance': clearance, 'diff_pair_gap': 0.25, 'diff_pair_via_gap': 0.25,
            'diff_pair_width': 0.2, 'line_style': 0, 'microvia_diameter': 0.3, 'microvia_drill': 0.1,
            'name': name, 'pcb_color': 'rgba(0, 0, 0, 0.000)', 'schematic_color': 'rgba(0, 0, 0, 0.000)',
            'track_width': track, 'via_diameter': via, 'via_drill': drill, 'wire_width': 6}


def write_project():
    """The project file: net classes and the smallest sizes the design check accepts."""
    pro = {
        'board': {'3dviewports': [], 'design_settings': {
            'defaults': {}, 'diff_pair_dimensions': [], 'drc_exclusions': [],
            'rules': {'min_clearance': 0.2, 'min_copper_edge_clearance': 0.5, 'min_track_width': 0.25,
                      'min_via_diameter': 0.8, 'min_through_hole_diameter': 0.4, 'min_via_annular_width': 0.15,
                      'min_hole_clearance': 0.25, 'min_hole_to_hole': 0.25, 'min_resolved_spokes': 1},
            'track_widths': [0.0, 0.3, 0.8, 1.0, 2.0], 'via_dimensions': []},
            'layer_presets': [], 'viewports': []},
        'boards': [], 'cvpcb': {'equivalence_files': []}, 'libraries': {'pinned_footprint_libs': [], 'pinned_symbol_libs': []},
        'meta': {'filename': 'carillon.kicad_pro', 'version': 3},
        'net_settings': {
            'classes': [netclass('Default', 0.2, 0.3, 0.8, 0.4), netclass('Power', 0.25, 1.0, 1.2, 0.6)],
            'meta': {'version': 4}, 'net_colors': None, 'netclass_assignments': None,
            'netclass_patterns': [{'netclass': 'Power', 'pattern': p}
                                  for p in ('+12V', 'GND', '+5V', 'S*')]},
        'pcbnew': {'last_paths': {}, 'page_layout_descr_file': ''},
        'schematic': {'legacy_lib_dir': '', 'legacy_lib_list': []},
        'sheets': [[ROOT_UUID, 'Root']], 'text_variables': {},
    }
    json.dump(pro, open(os.path.join(OUT, 'carillon.kicad_pro'), 'w'), indent=2)


POSITIONS = {
    'A1': (63.5, 109.22, 0),
    'R1': (111.76, 119.38, 0),
    'D7': (165.1, 71.12, 0), 'D6': (215.9, 71.12, 0), 'D5': (266.7, 71.12, 0), 'D4': (317.5, 71.12, 0),
    'D1': (165.1, 127, 0), 'D2': (215.9, 127, 0), 'D3': (266.7, 127, 0),
    'J1': (368.3, 203.2, 0),
    'J4': (27.94, 238.76, 0), 'F1': (50.8, 241.3, 0), 'D8': (81.28, 241.3, 0), 'C3': (106.68, 241.3, 0),
    'J5': (120.65, 68.58, 0),
    'R17': (114.3, 190.5, 0), 'R18': (127, 190.5, 0), 'C1': (139.7, 190.5, 0),
    'PS1': (139.7, 241.3, 0), 'J2': (187.96, 238.76, 0),
    'H1': (238.76, 251.46, 0), 'H2': (251.46, 251.46, 0), 'H3': (264.16, 251.46, 0), 'H4': (276.86, 251.46, 0),
}


# the protection resistors, in two rows under the ESP32 board: R2 to R9, then R10 to R16
for _k in range(15):
    POSITIONS[f'R{_k + 2}'] = (25.4 + 12.7 * (_k % 8), 160.02 if _k < 8 else 190.5, 0)


def main():
    parts, nets = design.build()
    sh = Sheet()
    for ref, p in parts.items():
        x, y, rot = POSITIONS[ref]
        kw = {}
        if ref[0] in 'CR':
            kw = dict(ref_at=(x + 3.81, y - 1.27), value_at=(x + 5.08, y + 1.27))
        if ref in ('C3', 'F1'):
            kw = dict(ref_at=(x + 3.81, y - 1.27), value_at=(x + 8.89, y + 1.27))
        if ref[0] == 'H':
            kw = dict(ref_at=(x, y - 5.08), value_at=(x, y + 5.08))
        if ref == 'PS1':
            kw = dict(ref_at=(x, y - 7.62), value_at=(x + 10.16, y + 7.62))
        if ref == 'J1':
            kw = dict(ref_at=(x + 1.27, y - 20.32), value_at=(x + 1.27, y + 22.86))
        sh.place(ref, p['lib'], x, y, p['value'], p['footprint'], rot, **kw)

    of_pin = {}
    for name, pins in nets.items():
        for rp in pins:
            assert rp not in of_pin, (rp, name, of_pin[rp])
            of_pin[rp] = name
    for (ref, number), name in of_pin.items():
        sh.connect(ref, number, name)

    # every other pin is deliberately left open
    for ref in parts:
        lib_id = sh.placed[ref][0]
        for number in sh.pins[lib_id]:
            if (ref, number) in sh.used:
                continue
            if ref[0] == 'D' and design.DRV_PINS[number] == 'NC':
                continue
            sh.no_connect(ref, number)

    sh.flag('+12V', 208.28, 238.76)
    sh.flag('GND', 208.28, 251.46)

    # notes
    x0 = 384.81
    jx, jy, _ = POSITIONS['J1']
    sh.text('Bell', x0 - 7.62, jy - 20.32, bold=True)
    for s in range(1, 15):
        bell = design.BELLS[s - 1] if s <= 13 else 'spare'
        sh.text(bell, x0 - 7.62, jy - 15.24 + 2.54 * (s - 1) - 1.0)
    sh.text('Carillon: 13 solenoids on DRV8833 modules, one ESP32 pin per bell', 20.32, 20.32, 2.54, bold=True)
    sh.text(f'One bell:  ESP32 GPIO (Gn)  >  {design.SERIES_R}  >  DRV8833 xIN2 (INn)  >  xO2 (Sn)  >  solenoid  >  GND.\n'
            'xIN1 is grounded on every channel, so xIN2 high puts 12 V on xO2 and low switches it off.',
            20.32, 27.94)
    sh.text(f'Protection resistors: R2 to R15 on the lines of S1 to S14, R16 on the STBY line.\n'
            'A failed driver can put 12 V on its input: the resistor keeps the ESP32 pin to a few mA.',
            20.32, 147.32)
    sh.text(f'12 V measurement: R17 and R18 divide the 12 V by 5.5 for {design.SENSE_GPIO} (12 V reads 2.16 V).\n'
            f'Optional: without R17, {design.SENSE_GPIO} is a free pin of the expansion zone.',
            152.4, 187.96)
    sh.text('Expansion zone: one hole per unused pin of the ESP32 board.\n'
            '35, 36, 37: taken by the memory on some modules.  19, 20: USB.\n'
            '0, 3, 45, 46: read at reset, keep them free then.  TX, RX: serial console.',
            20.32, 43.18)
    sh.text('Solenoids off until the firmware runs\n'
            f'The STBY pin of every driver is on {design.STBY_GPIO} through R16, and R1 holds it low: the drivers sleep, with\n'
            'their outputs off whatever their inputs do, from power-on, during a reset of the ESP32 and\n'
            f'while it is flashed. The firmware sets every bell pin low, then raises {design.STBY_GPIO}.\n'
            'Never tie STBY high: a driver awake with a floating input can switch its solenoid on.',
            165.1, 157.48)
    sh.text('Solenoid return\n'
            f'J1 carries one wire per solenoid (S14: spare channel of D3, on IO{design.SPARE_GPIO}, not in the firmware).\n'
            'The other wire of every solenoid goes to GND on the distributor board:\n'
            'bring that GND back to J2 with a wire sized for 5 A.',
            262.89, 187.96)
    sh.text('Power: 12 V from the USB-C PD trigger on J4, through the fuse F1 (5x20 mm, 5 A slow).\n'
            'D8 conducts if the 12 V is wired backwards, until F1 blows. C3 is optional.\n'
            'PS1 makes 5 V for the 5V pin of the ESP32 board. Its 3V3 pin only feeds the expansion zone.',
            20.32, 213.36)

    tree = S('kicad_sch', S('version', 20260306), S('generator', 'eeschema'), S('generator_version', '10.0'),
             S('uuid', ROOT_UUID), S('paper', 'A3'),
             S('title_block', S('title', 'Carillon'), S('date', '2026-12-14'), S('rev', '2'),
               S('comment', 1, 'Generated by tools/gen_sch.py from tools/design.py')),
             S('lib_symbols', *[sh.libs[k] for k in sorted(sh.libs)]))
    tree += sh.items
    tree.append(S('sheet_instances', S('path', '/', S('page', '1'))))
    tree.append(S('embedded_fonts', Sym('no')))
    open(os.path.join(OUT, 'carillon.kicad_sch'), 'w').write(dump(tree) + '\n')

    lib = S('kicad_symbol_lib', S('version', 20251024), S('generator', 'kicad_symbol_editor'),
            S('generator_version', '10.0'), *sh.own.values())
    open(os.path.join(OUT, 'carillon.kicad_sym'), 'w').write(dump(lib) + '\n')
    # Library tables of the project: its own library, and the standard ones it uses, so that the
    # project checks cleanly even where KiCad's global tables were never set up.
    sym = sorted({k.split(':')[0] for k in sh.libs} - {'carillon'})
    fpl = sorted({p['footprint'].split(':')[0] for p in parts.values()} - {'carillon'})
    rows = ['\t(lib (name "carillon")(type "KiCad")(uri "${KIPRJMOD}/carillon.kicad_sym")(options "")(descr "Carillon board modules"))']
    rows += [f'\t(lib (name "{n}")(type "KiCad")(uri "${{KICAD10_SYMBOL_DIR}}/{n}.kicad_sym")(options "")(descr ""))' for n in sym]
    open(os.path.join(OUT, 'sym-lib-table'), 'w').write('(sym_lib_table\n\t(version 7)\n' + '\n'.join(rows) + '\n)\n')
    rows = ['\t(lib (name "carillon")(type "KiCad")(uri "${KIPRJMOD}/carillon.pretty")(options "")(descr "Carillon board modules"))']
    rows += [f'\t(lib (name "{n}")(type "KiCad")(uri "${{KICAD10_FOOTPRINT_DIR}}/{n}.pretty")(options "")(descr ""))' for n in fpl]
    open(os.path.join(OUT, 'fp-lib-table'), 'w').write('(fp_lib_table\n\t(version 7)\n' + '\n'.join(rows) + '\n)\n')
    write_project()
    print(f'{len(parts)} parts, {len(nets)} nets, {len(of_pin)} pins connected')


if __name__ == '__main__':
    main()
