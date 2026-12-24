#!/usr/bin/env python3
"""Write carillon.pretty (the project's own footprints) and carillon.kicad_pcb from design.py.

Run it with the Python of KiCad, from the pcb folder:   tools/kpy tools/gen_pcb.py
Lengths are in mm, measured from the top left corner of the board.
"""
import os
import subprocess
import sys
import xml.etree.ElementTree as ET

import pcbnew

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import design
from gen_sch import uid, ROOT_UUID
from route import Router

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.dirname(HERE)
STOCK = os.environ.get('KICAD_FP_DIR', '/app/extensions/Library/footprints')
PRETTY = os.path.join(OUT, 'carillon.pretty')

# ---------------------------------------------------------------- floor plan
G = 1.27
W, H = 156.21, 95.25
OX, OY = 50.8, 50.8                      # where the board sits on the KiCad sheet

ESP_RIGHT, ESP_Y = 34.29, 36.83          # top pin of the GPIO 35-42 row of the ESP32 board
ESP_X = ESP_RIGHT - design.ESP32_ROW_SPACINGS[0]   # its pin 1 (3V3), in the first spacing listed
ANTENNA = (7.5, 26.5, 35.5, 35.3)        # no copper under the ESP32 antenna
# no track beside or above the antenna either: the bell lines leave the ESP32 on the driver side
ANTENNA_SIDES = [(0, 20.0, 7.5, 37.5), (0, 20.0, 35.5, 26.5)]

# Expansion zone: two columns of holes right of the ESP32 board, on the rows of its pins
EXP_X = ESP_RIGHT + 5.08                 # column 1; column 2 is 2.54 further
# Protection resistors, lying under the ESP32 board (it stands on socket strips) in two columns.
# COL_A and COL_B: the pad nearest the left pin row; the other pad is 7.62 further right.
COL_A, COL_B = ESP_X + 3.81, ESP_X + 13.97
# line S1 to S14 -> (column, row of the ESP32 pin rows, 1 to 22); two resistors of one column
# are never on neighbouring rows
SERIES_CELL = {1: ('A', 4), 2: ('B', 4), 3: ('A', 6), 4: ('A', 8), 5: ('A', 19), 6: ('B', 10), 7: ('A', 10),
               8: ('A', 12), 9: ('B', 6), 10: ('A', 15), 11: ('B', 16), 12: ('A', 17), 13: ('B', 18), 14: ('B', 20)}
STBY_CELL = ('B', 8)
SENSE_C_ROW = 2                          # C1, in column B, beside the measuring pin

SLOT_X = [round(54.61 + 22.86 * k, 2) for k in range(4)]   # left pin of each driver slot
ROW1_IN, ROW1_OUT = 25.4, 40.64          # upper row of drivers: inputs above, outputs below
ROW2_OUT, ROW2_IN = 54.61, 69.85         # lower row: outputs above, inputs below
ROW1 = ['D4', 'D5', 'D6', 'D7']
ROW2 = ['D1', 'D2', 'D3']
LANE0 = 43.18                            # first solenoid track between the rows; one every 1.27
J1_X, J1_Y = 106.68, 7.62                # pin 1 (S1, C4) of the solenoid header: along the top edge, C5 at the right
RISE_X = 143.51                          # first solenoid track going up, right of the drivers; one every 1.27
TOP_LANE0 = 19.05                        # first solenoid track under the header; the next ones 1.27 higher each

BUS1_Y, BUS2_Y = 33.02, 62.23            # 12 V under the upper and the lower drivers
LINK_X = 49.53                           # 12 V joining the two, left of the drivers
FEED_X = 121.92                          # 12 V going down to C3
FUSE_X, DIODE_X = 128.27, 138.43         # fuse and diode, where an eighth driver would be

W_SIGNAL, W_SOL, W_5V = 0.3, 0.8, 0.8
# the order in which the bell lines are routed
ORDER = (9, 10, 11, 12, 13, 14, 8, 7, 6, 5, 4, 3, 2, 1)
CLEAR = 0.2
CLEAR_POWER = 0.25                       # the Power net class: 12 V, 5 V, GND, solenoids
OPTIONAL = ('C1', 'C3', 'D8', 'R17', 'R18')    # marked (opt.) on the board: it works without them
HOLES = [(3.81, 3.81), (W - 3.81, 3.81), (3.81, H - 3.81), (W - 3.81, H - 3.81)]


def schematic_nets():
    """(ref, pin) -> net name, as KiCad derives them from carillon.kicad_sch."""
    tmp = os.path.join(OUT, 'netlist.tmp.xml')
    subprocess.run(['kicad-cli', 'sch', 'export', 'netlist', '--format', 'kicadxml', '-o', tmp,
                    os.path.join(OUT, 'carillon.kicad_sch')], check=True, capture_output=True)
    net_of = {}
    for net in ET.parse(tmp).getroot().iter('net'):
        for node in net.iter('node'):
            net_of[(node.get('ref'), node.get('pin'))] = net.get('name')
    os.remove(tmp)
    return net_of


def mm(v):
    return pcbnew.FromMM(float(v))


def pt(x, y):
    return pcbnew.VECTOR2I(mm(x + OX), mm(y + OY))


# ---------------------------------------------------------------- the project's footprints

def fp_text(kind, text, x, y, layer, size=1.0, justify=None, angle=0):
    j = f' (justify {justify})' if justify else ''
    head = f'(property "{kind}" "{text}"' if kind in ('Reference', 'Value') else f'(fp_text user "{text}"'
    return (f'  {head} (at {x:.3f} {y:.3f} {angle}) (layer "{layer}")\n'
            f'    (effects (font (size {size} {size}) (thickness {size * 0.15:.3f})){j}))\n')


def fp_rect(x1, y1, x2, y2, layer, width=0.12):
    return (f'  (fp_rect (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) '
            f'(stroke (width {width}) (type solid)) (fill none) (layer "{layer}"))\n')


def fp_line(x1, y1, x2, y2, layer, width=0.12):
    return (f'  (fp_line (start {x1:.3f} {y1:.3f}) (end {x2:.3f} {y2:.3f}) '
            f'(stroke (width {width}) (type solid)) (layer "{layer}"))\n')


def fp_pad(number, x, y, square=False, size=1.7, drill=1.0):
    shape = 'rect' if square else 'circle'
    return (f'  (pad "{number}" thru_hole {shape} (at {x:.3f} {y:.3f}) (size {size} {size}) '
            f'(drill {drill}) (layers "*.Cu" "*.Mask"))\n')


def fp_file(name, descr, body):
    os.makedirs(PRETTY, exist_ok=True)
    text = (f'(footprint "{name}" (version 20240108) (generator "pcbnew") (generator_version "8.0")\n'
            f'  (layer "F.Cu")\n  (descr "{descr}")\n  (attr through_hole)\n{body})\n')
    open(os.path.join(PRETTY, name + '.kicad_mod'), 'w').write(text)


def write_footprints():
    # ESP32 board: 22 + 22 pins. The right row is fixed, the left row has holes for each spacing.
    R = 22.86
    lefts = [R - s for s in design.ESP32_ROW_SPACINGS]
    x1, x2 = min(lefts) - 1.27, R + 1.27
    y1, y2 = -8.6, 53.34 + 4.7
    b = fp_text('Reference', 'REF**', R / 2, 20.32, 'F.SilkS')
    b += fp_text('Value', 'ESP32-S3-DevKitC-1', R / 2, 24.13, 'F.Fab')
    b += fp_rect(x1, y1, x2, y2, 'F.SilkS') + fp_rect(x1, y1, x2, y2, 'F.Fab', 0.1)
    # the courtyard is the two socket strips: resistors lie under the board, between them
    b += fp_rect(min(lefts) - 1.52, -1.52, max(lefts) + 1.52, 53.34 + 1.52, 'F.CrtYd', 0.05)
    b += fp_rect(R - 1.52, -1.52, R + 1.52, 53.34 + 1.52, 'F.CrtYd', 0.05)
    b += fp_line(x1, -2.0, x2, -2.0, 'F.SilkS')
    b += fp_text('', 'ANTENNA', R / 2, -5.3, 'F.SilkS', 1.2)
    b += fp_text('', 'USB', R / 2, 55.6, 'F.SilkS', 1.5)
    for i in range(22):
        y = 2.54 * i
        for x in lefts:
            b += fp_pad(i + 1, x, y, square=(i == 0))
        b += fp_pad(23 + i, R, y)
        b += fp_text('', design.ESP32_LEFT[i].replace('IO', ''), max(lefts) + 1.2, y, 'F.SilkS', 0.8, 'left')
        b += fp_text('', design.ESP32_RIGHT[i].replace('IO', ''), R - 1.2, y, 'F.SilkS', 0.8, 'right')
    spac = ' or '.join(f'{s:g}' for s in design.ESP32_ROW_SPACINGS)
    fp_file('ESP32-S3-DevKitC-1_Socket',
            f'ESP32-S3-DevKitC-1 type board on two 1x22 socket strips, rows {spac} mm apart', b)

    # expansion zone: origin on the hole of column 1, row 1
    b = fp_text('Reference', 'REF**', 1.27, -3.0, 'F.SilkS')
    b += fp_text('Value', 'Expansion', 1.27, 56.5, 'F.Fab')
    b += fp_rect(-1.52, -1.52, 4.06, 53.34 + 1.52, 'F.CrtYd', 0.05)
    for k, (name, col, row, _) in enumerate(design.EXPANSION):
        x, y = 2.54 * (col - 1), 2.54 * (row - 1)
        b += fp_pad(k + 1, x, y, square=(k == 0))
        if col == 1:
            b += fp_text('', name, -1.2, y, 'F.SilkS', 0.8, 'right')
        else:
            b += fp_text('', name, 2.54 + 1.2, y, 'F.SilkS', 0.8, 'left')
    fp_file('ESP32_Expansion', 'Holes for the unused pins of the ESP32 board, 2.54 mm grid', b)

    # DRV8833 module: 8 + 8 pins
    S = design.DRV_ROW_SPACING
    x1, x2, y1, y2 = -1.63, S + 1.63, -1.36, 17.78 + 1.36
    b = fp_text('Reference', 'REF**', S / 2, 8.89, 'F.SilkS', 1.2, angle=90)
    b += fp_text('Value', 'DRV8833_Module', S / 2 + 2, 8.89, 'F.Fab', angle=90)
    b += fp_rect(x1, y1, x2, y2, 'F.SilkS') + fp_rect(x1, y1, x2, y2, 'F.Fab', 0.1)
    b += fp_rect(x1 - 0.25, y1 - 0.25, x2 + 0.25, y2 + 0.25, 'F.CrtYd', 0.05)
    for number, name in design.DRV_PINS.items():
        k = int(number)
        if k <= 8:
            x, y = 0, 2.54 * (k - 1)
            b += fp_text('', name, 2.9, y, 'F.SilkS', 0.8)
        else:
            x, y = S, 2.54 * (16 - k)
            b += fp_text('', name, S - 2.9, y, 'F.SilkS', 0.8)
        b += fp_pad(number, x, y, square=(k == 1))
    fp_file('DRV8833_Module_Socket',
            f'Red DRV8833 dual H-bridge module on two 1x08 socket strips, rows {S:g} mm apart', b)

    # converter module: four pins at the corners of a rectangle
    Wd, L = design.BUCK_WIDTH, design.BUCK_LENGTH
    b = fp_text('Reference', 'REF**', L / 2, -3.2, 'F.SilkS')
    b += fp_text('Value', 'Buck_Module', L / 2, Wd / 2, 'F.Fab')
    b += fp_rect(-1.6, -2.0, L + 1.6, Wd + 2.0, 'F.SilkS') + fp_rect(-1.85, -2.25, L + 1.85, Wd + 2.25, 'F.CrtYd', 0.05)
    for number, name, x, y in (('1', 'IN+', 0, 0), ('2', 'IN-', 0, Wd), ('3', 'OUT+', L, 0), ('4', 'OUT-', L, Wd)):
        b += fp_pad(number, x, y, square=(number == '1'))
        b += fp_text('', name, x + (2.0 if x == 0 else -2.0), y, 'F.SilkS', 0.8, 'left' if x == 0 else 'right')
    fp_file('Buck_Module_4pin',
            f'Step-down converter module, four pins: IN+ and IN- {Wd:g} mm apart, OUT+ and OUT- {L:g} mm from them', b)


# ---------------------------------------------------------------- the board

class Board:
    def __init__(self):
        self.b = pcbnew.BOARD()
        self.b.SetCopperLayerCount(2)
        self.parts, self.netlist = design.build()
        self.net_of = schematic_nets()
        # the schematic's name of each net of design.py: labels get a leading slash there
        self.kname = {name: self.net_of[pins[0]] for name, pins in self.netlist.items()}
        for name, pins in self.netlist.items():
            assert all(self.net_of[rp] == self.kname[name] for rp in pins), name
        self.nets = {}
        for name in sorted(set(self.net_of.values())):
            n = pcbnew.NETINFO_ITEM(self.b, name)
            self.b.Add(n)
            self.nets[name] = n
        self.fps = {}
        self.r = Router(W, H, bottom_factor=3.0)
        self.r.add_keepout(*ANTENNA)
        for k in ANTENNA_SIDES:
            self.r.add_keepout(*k)

    # -- footprints
    def place(self, ref, anchor, x, y, rot=0):
        """Put the footprint of ref on the board, turned by rot, with its pad `anchor` at (x, y)."""
        lib, name = self.parts[ref]['footprint'].split(':')
        path = PRETTY if lib == 'carillon' else os.path.join(STOCK, lib + '.pretty')
        fp = pcbnew.FootprintLoad(path, name)
        assert fp, (ref, lib, name)
        fp.SetFPID(pcbnew.LIB_ID(lib, name))
        fp.SetReference(ref)
        fp.SetValue(self.parts[ref]['value'])
        fp.SetPath(pcbnew.KIID_PATH(f'/{uid("sym", ref)}'))
        fp.SetSheetname('/')
        fp.SetSheetfile('carillon.kicad_sch')
        fp.SetOrientationDegrees(rot)
        fp.SetPosition(pcbnew.VECTOR2I(0, 0))
        a = next(p for p in fp.Pads() if p.GetNumber() == anchor) if anchor else None
        off = a.GetPosition() if a else pcbnew.VECTOR2I(0, 0)
        fp.SetPosition(pcbnew.VECTOR2I(mm(x + OX) - off.x, mm(y + OY) - off.y))
        for p in fp.Pads():
            net = self.net_of.get((ref, p.GetNumber()))
            if net:
                p.SetNet(self.nets[net])
        self.b.Add(fp)
        self.fps[ref] = fp
        return fp

    def pad(self, ref, number):
        """Position of a pad (the first one carrying this number)."""
        for p in self.fps[ref].Pads():
            if p.GetNumber() == number:
                q = p.GetPosition()
                return round(pcbnew.ToMM(q.x) - OX, 4), round(pcbnew.ToMM(q.y) - OY, 4)
        raise KeyError((ref, number))

    def register_pads(self):
        """Tell the router about every pad."""
        self.pads_of = {}
        for ref, fp in self.fps.items():
            for p in fp.Pads():
                q = p.GetPosition()
                x, y = pcbnew.ToMM(q.x) - OX, pcbnew.ToMM(q.y) - OY
                size = p.GetSize(pcbnew.F_Cu)
                w, h = pcbnew.ToMM(size.x), pcbnew.ToMM(size.y)
                if round(p.GetOrientationDegrees()) % 180 == 90:
                    w, h = h, w
                net = self.net_of.get((ref, p.GetNumber()))
                if p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH:
                    self.r.add_pad(None, x, y, 6.4, 6.4, 'circle')      # room for the screw head
                    continue
                shape = {pcbnew.PAD_SHAPE_CIRCLE: 'circle', pcbnew.PAD_SHAPE_OVAL: 'oval'}.get(
                    p.GetShape(pcbnew.F_Cu), 'rect')
                self.r.add_pad(net, x, y, w, h, shape)
                if net:
                    self.pads_of.setdefault(net, []).append((x, y, (0, 1)))

    # -- copper
    def track(self, net, layer, points, width, join=True, obstacle=True):
        """join: the router may start from this track. obstacle: the router does not know it yet."""
        net = self.kname.get(net, net)
        for (x1, y1), (x2, y2) in zip(points, points[1:]):
            if (x1, y1) == (x2, y2):
                continue
            t = pcbnew.PCB_TRACK(self.b)
            t.SetStart(pt(x1, y1))
            t.SetEnd(pt(x2, y2))
            t.SetWidth(mm(width))
            t.SetLayer(pcbnew.B_Cu if layer else pcbnew.F_Cu)
            t.SetNet(self.nets[net])
            self.b.Add(t)
            if obstacle:
                self.r.add_track(net, layer, x1, y1, x2, y2, width)
            if join:
                self.r.join(net, layer, x1, y1, x2, y2)

    def via(self, net, x, y, dia=0.8, drill=0.4):
        net = self.kname.get(net, net)
        v = pcbnew.PCB_VIA(self.b)
        v.SetPosition(pt(x, y))
        try:
            v.SetWidth(pcbnew.F_Cu, mm(dia))
        except TypeError:
            v.SetWidth(mm(dia))
        v.SetDrill(mm(drill))
        v.SetLayerPair(pcbnew.F_Cu, pcbnew.B_Cu)
        v.SetNet(self.nets[net])
        self.b.Add(v)

    def autoroute(self, net, width=W_SIGNAL, clear=CLEAR):
        net = self.kname[net]
        tracks, vias = self.r.route_net(net, self.pads_of[net], width, clear)
        for layer, x1, y1, x2, y2 in tracks:
            self.track(net, layer, [(x1, y1), (x2, y2)], width, join=False, obstacle=False)
        for x, y in vias:
            self.via(net, x, y)
        return len(tracks), len(vias)

    def link(self, net, start, targets, width):
        """A track from the pad at `start` to the first of the pads at `targets` that can be reached.

        For a net of the Power class (clearance 0.25): the router is told a track 0.1 wider, so
        that the thin tracks routed later, which keep 0.2 from what they know, stay 0.25 away."""
        k = self.kname[net]
        for target in targets:
            try:
                tracks, vias = self.r.route_net(k, [start + ((0, 1),), target + ((0, 1),)], width + 0.1, CLEAR_POWER)
            except RuntimeError:
                continue
            for layer, x1, y1, x2, y2 in tracks:
                self.track(net, layer, [(x1, y1), (x2, y2)], width, join=False, obstacle=False)
            for x, y in vias:
                self.via(net, x, y)
            return target
        raise RuntimeError(f'{net}: no path from {start}')

    # -- drawings
    def text(self, s, x, y, size=1.0, justify='left', layer=pcbnew.F_SilkS, angle=0):
        t = pcbnew.PCB_TEXT(self.b)
        t.SetText(s)
        t.SetPosition(pt(x, y))
        t.SetLayer(layer)
        t.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
        t.SetTextThickness(mm(size * 0.15))
        t.SetHorizJustify({'left': pcbnew.GR_TEXT_H_ALIGN_LEFT, 'right': pcbnew.GR_TEXT_H_ALIGN_RIGHT,
                           'center': pcbnew.GR_TEXT_H_ALIGN_CENTER}[justify])
        if angle:
            t.SetTextAngleDegrees(angle)
        self.b.Add(t)

    def line(self, x1, y1, x2, y2, layer, width=0.1):
        s = pcbnew.PCB_SHAPE(self.b)
        s.SetShape(pcbnew.SHAPE_T_SEGMENT)
        s.SetStart(pt(x1, y1))
        s.SetEnd(pt(x2, y2))
        s.SetLayer(layer)
        s.SetWidth(mm(width))
        self.b.Add(s)

    def outline(self, radius=3.0):
        r = radius
        k = r * (1 - 0.7071068)
        E = pcbnew.Edge_Cuts
        self.line(r, 0, W - r, 0, E)
        self.line(W, r, W, H - r, E)
        self.line(W - r, H, r, H, E)
        self.line(0, H - r, 0, r, E)
        for (sx, sy), (mx, my), (ex, ey) in (((0, r), (k, k), (r, 0)), ((W - r, 0), (W - k, k), (W, r)),
                                             ((W, H - r), (W - k, H - k), (W - r, H)), ((r, H), (k, H - k), (0, H - r))):
            a = pcbnew.PCB_SHAPE(self.b)
            a.SetShape(pcbnew.SHAPE_T_ARC)
            a.SetArcGeometry(pt(sx, sy), pt(mx, my), pt(ex, ey))
            a.SetLayer(E)
            a.SetWidth(mm(0.1))
            self.b.Add(a)

    def zone(self, layer, net=None, rect=None, keepout=False):
        z = pcbnew.ZONE(self.b)
        x1, y1, x2, y2 = rect or (0, 0, W, H)
        o = z.Outline()
        o.NewOutline()
        for x, y in ((x1, y1), (x2, y1), (x2, y2), (x1, y2)):
            o.Append(mm(x + OX), mm(y + OY))
        if keepout:
            z.SetIsRuleArea(True)
            z.SetDoNotAllowZoneFills(True)
            z.SetDoNotAllowTracks(True)
            z.SetDoNotAllowVias(True)
            z.SetDoNotAllowPads(False)
            z.SetDoNotAllowFootprints(False)
            ls = pcbnew.LSET()
            ls.AddLayer(pcbnew.F_Cu)
            ls.AddLayer(pcbnew.B_Cu)
            z.SetLayerSet(ls)
            z.SetZoneName('ESP32 antenna')
        else:
            z.SetLayer(layer)
            z.SetNetCode(self.nets[self.kname[net]].GetNetCode())
            z.SetLocalClearance(mm(0.3))
            z.SetMinThickness(mm(0.25))
            z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
            z.SetThermalReliefGap(mm(0.4))
            z.SetThermalReliefSpokeWidth(mm(0.6))
            z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
        self.b.Add(z)
        return z


def chamfer(points, c=G):
    """Replace every right-angle corner of a path by a 45 degree cut of length c on each side."""
    out = [points[0]]
    for a, b, d in zip(points, points[1:], points[2:]):
        ux, uy = b[0] - a[0], b[1] - a[1]
        vx, vy = d[0] - b[0], d[1] - b[1]
        lu, lv = (ux * ux + uy * uy) ** 0.5, (vx * vx + vy * vy) ** 0.5
        if abs(ux * vx + uy * vy) < 1e-9 and lu > c and lv > c:
            out.append((b[0] - ux / lu * c, b[1] - uy / lu * c))
            out.append((b[0] + vx / lv * c, b[1] + vy / lv * c))
        else:
            out.append(b)
    out.append(points[-1])
    return [(round(x, 4), round(y, 4)) for x, y in out]


def main():
    write_footprints()
    B = Board()
    dp = design.drv_pin

    # ---- placement
    B.place('A1', '1', ESP_X, ESP_Y)
    for k, ref in enumerate(ROW1):       # turned so that the output side faces down
        B.place(ref, '1', round(SLOT_X[k] + 17.78, 2), ROW1_IN, -90)
        assert B.pad(ref, dp('VM')[0]) == (round(SLOT_X[k] + 17.78, 2), ROW1_OUT), B.pad(ref, dp('VM')[0])
    for k, ref in enumerate(ROW2):       # output side up
        B.place(ref, '1', SLOT_X[k], ROW2_IN, 90)
        assert B.pad(ref, dp('VM')[0]) == (SLOT_X[k], ROW2_OUT), B.pad(ref, dp('VM')[0])
    B.place('J5', '1', EXP_X, ESP_Y)
    row_y = lambda row: round(ESP_Y + 2.54 * (row - 1), 2)
    cells = {f'R{s + 1}': (f'G{s}', c) for s, c in SERIES_CELL.items()}
    cells['R16'] = ('AWAKE', STBY_CELL)
    stubs = []                                   # (net, pin of the ESP32 board, pad 1 of the resistor)
    for ref, (net, (col, row)) in cells.items():
        pin = next(rp for rp in B.netlist[net] if rp[0] == 'A1')
        px, py = B.pad(*pin)
        x = COL_A if col == 'A' else COL_B
        if px > x:                               # fed from the right pin row: pad 1 on that side
            B.place(ref, '1', x + 7.62, row_y(row), 180)
        else:
            B.place(ref, '1', x, row_y(row))
        assert abs(py - row_y(row)) < 2.6, (ref, py, row)
        stubs.append((net, (px, py), B.pad(ref, '1')))
    B.place('C1', '1', COL_B + 7.62, row_y(SENSE_C_ROW), 180)
    B.place('R1', '1', 69.85, 81.28)
    B.place('R17', '1', 69.85, 85.09)            # 12 V end towards PS1
    B.place('R18', '1', 77.47, 88.9, 180)        # its measuring end under that of R17
    B.place('PS1', '1', LINK_X, 80.01)           # IN+ under the 12 V link
    B.place('J1', '1', J1_X, J1_Y, 90)           # pins left to right
    assert B.pad('J1', '14') == (round(J1_X + 13 * 2.54, 2), J1_Y), B.pad('J1', '14')
    B.place('J4', '1', 111.76, 88.9)
    B.place('J2', '1', 99.06, 6.35, 180)         # left of the solenoid header, wires entering from the top edge
    B.place('C3', '1', 107.95, 77.47, 180)
    B.place('F1', '1', FUSE_X, 88.9, 90)         # fuse: inlet end at the bottom, 12 V end at the top
    B.place('D8', '1', DIODE_X, 66.04, -90)      # cathode (12 V) at the top
    assert B.pad('F1', '2')[0] == FUSE_X and B.pad('D8', '2')[0] == DIODE_X, (B.pad('F1', '2'), B.pad('D8', '2'))
    for i, (x, y) in enumerate(HOLES):
        B.place(f'H{i + 1}', None, x, y)
    for ref in ('J2', 'J4', 'C3', 'F1', 'D8'):   # heavy current: no thermal relief
        for p in B.fps[ref].Pads():
            p.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
    B.register_pads()

    # ---- solenoid tracks, no crossing: a comb between the two rows of drivers, up the right
    # side of the board, then back to the left under the header. Upper drivers on the top layer,
    # lower drivers on the bottom layer.
    for s in range(1, 15):
        drv, ch = design.SOLENOID_DRIVER[s]
        px, py = B.pad(drv, dp(f'{ch}O2')[0])
        jx, jy = B.pad('J1', str(s))
        k = s - 1 if s <= 8 else s - 9
        lane = LANE0 + G * (k if s <= 8 else 2 + k)
        xv, yt = RISE_X + G * k, TOP_LANE0 - G * k
        B.track(f'S{s}', 0 if s <= 8 else 1,
                chamfer([(px, py), (px, lane), (xv, lane), (xv, yt), (jx, yt), (jx, jy)]), W_SOL)

    # ---- 12 V: one bar under each row of drivers, joined at the left, fed from the inlet
    x_last = round(SLOT_X[3] + 17.78, 2)
    B.track('+12V', 0, [(LINK_X, BUS1_Y), (x_last, BUS1_Y)], 3.0)
    B.track('+12V', 0, [(LINK_X, BUS1_Y), (LINK_X, BUS2_Y)], 3.0)
    B.track('+12V', 0, [(LINK_X, BUS2_Y), (DIODE_X, BUS2_Y)], 3.0)
    for ref in ROW1:
        x, y = B.pad(ref, dp('VM')[0])
        B.track('+12V', 0, [(x, BUS1_Y), (x, y)], 1.5)
    for ref in ROW2:
        x, y = B.pad(ref, dp('VM')[0])
        B.track('+12V', 0, [(x, BUS2_Y), (x, y)], 1.5)
    B.track('+12V', 0, [(LINK_X, BUS2_Y), B.pad('PS1', '1')], 1.5)
    cx, cy = B.pad('C3', '1')
    B.track('+12V', 0, [(FEED_X, BUS2_Y), (FEED_X, cy), (cx, cy)], 1.5)
    B.track('+12V', 0, [(FUSE_X, BUS2_Y), B.pad('F1', '2')], 2.0)
    B.track('+12V', 0, [(DIODE_X, BUS2_Y), B.pad('D8', '1')], 1.5)
    B.track('VIN', 0, [B.pad('J4', '2'), B.pad('F1', '1')], 2.0)      # inlet to the fuse

    # ---- ESP32 pin to its protection resistor: straight, or along the pin's row then slanting
    for net, (px, py), (rx, ry) in stubs:
        hx = rx - 2.54 * (1 if rx > px else -1)
        B.track(net, 0, [(px, py), (rx, ry)] if py == ry else [(px, py), (hx, py), (rx, ry)], W_SIGNAL)

    # ---- expansion zone, column 1: each hole to the pin it faces, on the bottom layer so that
    # the top stays free for the bell lines running along the ESP32 board
    for k, (name, col, row, pin_name) in enumerate(design.EXPANSION):
        if col != 1:
            continue
        net = design.expansion_net(pin_name)
        hx, hy = B.pad('J5', str(k + 1))
        ground = net == 'GND'
        B.track(net, 1, [(ESP_RIGHT, hy), (hx, hy)], 0.5 if ground else W_SIGNAL, join=not ground)

    # ---- ESP32 board: the two holes of each left pin are one pin
    for i in range(1, 23):
        pads = [p for p in B.fps['A1'].Pads() if p.GetNumber() == str(i)]
        pts = sorted((round(pcbnew.ToMM(p.GetPosition().x) - OX, 4), round(pcbnew.ToMM(p.GetPosition().y) - OY, 4))
                     for p in pads)
        if len(pts) > 1:
            B.track(B.net_of[('A1', str(i))], 0, pts, 0.8, join=False)

    # ---- the GND pin of the ESP32 board beside the antenna: the ground fill cannot reach it
    # between the antenna and the bell lines, so it gets a track to a ground pin of D4,
    # drawn before the bell lines so that they go round it
    to = B.link('GND', B.pad('A1', '23'), [B.pad('D4', n) for n in ('9', '8', '14')], 0.5)
    print('GND link to', to)

    # ---- everything else is routed by the program
    # the wide ones first: the 12 V end of the measuring divider, and the 5 V, which has to go
    # round the bottom of the pin rows
    B.link('+12V', B.pad('R17', '1'), [B.pad('PS1', '1')], 0.5)
    print('+5V       ', B.autoroute('+5V', W_5V, CLEAR_POWER))
    order = [f'IN{s}' for s in ORDER] + ['STBY', 'VSENSE', 'IO46', 'IO3', 'IO18', 'IO15', 'RST', '3V3']
    for net in order:
        n = B.autoroute(net)
        print(f'{net:10s} {n[0]:3d} tracks {n[1]} vias')
    print('+12V      ', B.autoroute('+12V', 1.5, CLEAR_POWER))

    # ---- ground: both sides filled
    B.zone(None, rect=ANTENNA, keepout=True)
    B.zone(pcbnew.F_Cu, 'GND')
    B.zone(pcbnew.B_Cu, 'GND')
    B.outline()
    pcbnew.ZONE_FILLER(B.b).Fill(B.b.Zones())
    silk(B)
    pcbnew.SaveBoard(os.path.join(OUT, 'carillon.kicad_pcb'), B.b)
    print('saved')


def silk(B):
    def ref(name, x=None, y=None, angle=0, size=1.0):
        """Move the reference of a footprint, or hide it when no place is given."""
        f = B.fps[name].Reference()
        if x is None:
            f.SetVisible(False)
            return
        f.SetPosition(pt(x, y))
        f.SetTextAngleDegrees(angle)
        f.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
        f.SetTextThickness(mm(size * 0.15))

    B.text('Carillon 2024/2026', 9.0, 7.6, 2.5)
    B.text('Je vous aime mes gugusses Martin, Sylvestre, Ulysse, et Maman.', 9.0, 13.0, 1.4)
    B.text('Que vos Noëls soient joyeux et nombreux !', 9.0, 16.0, 1.4)
    B.text('13 solenoids, rev 2, 2026-12-14', 9.0, 19.3, 1.0)
    B.text('https://github.com/netgusto/carillon', 9.0, 21.6, 1.0)
    # the name of each driver beside its socket too: the one inside is hidden by the module
    for row, y in ((ROW1, (ROW1_IN + ROW1_OUT) / 2), (ROW2, (ROW2_IN + ROW2_OUT) / 2)):
        for k, name in enumerate(row):
            B.text(name, SLOT_X[k] - 2.54, y, 1.8, 'center', angle=90)
    for name in ('H1', 'H2', 'H3', 'H4', 'J1', 'J2', 'J4', 'J5', 'F1', 'D8', 'C1', 'C3'):
        ref(name)
    opt = lambda name: ' (opt.)' if name in OPTIONAL else ''
    x, y = B.pad('C3', '1')
    B.text(f"C3 {B.parts['C3']['value']}{opt('C3')}", x + 0.2, y + 6.5, 0.9, 'right')
    ref('A1', COL_B + 3.81, ESP_Y + 2.54 * 12)       # between the resistors
    # every resistor: its name and value. Above it under the ESP32 board, beside it elsewhere.
    for name in sorted(r for r in B.fps if r[0] == 'R'):
        ref(name)
        (x1, y1), (x2, y2) = B.pad(name, '1'), B.pad(name, '2')
        label = f"{name} {B.parts[name]['value']}{opt(name)}"
        if max(x1, x2) < ESP_RIGHT:
            B.text(label, (x1 + x2) / 2, y1 - 2.1, 0.8, 'center')
        else:
            B.text(label, max(x1, x2) + 1.7, y1, 0.8, 'left')
    x, y = B.pad('C1', '1')
    B.text(f"C1 {B.parts['C1']['value']}{opt('C1')}", x - 6.5, y, 0.8, 'right')
    x, y = B.pad('F1', '1')
    B.text('F1 fuse 5x20 mm, 5 A slow', x - 6.7, y - 11.3, 0.9, 'center', angle=90)
    x, y = B.pad('D8', '1')
    B.text(f"D8 {B.parts['D8']['value']} Schottky 3 A 40 V{opt('D8')}", x + 4.0, y + 7.62, 0.9, 'center', angle=90)
    B.text('EXPANSION', EXP_X + 1.27, ESP_Y - 2.6, 0.8, 'center')

    for s in range(1, 15):
        x, y = B.pad('J1', str(s))
        bell = design.BELLS[s - 1] if s <= 13 else 'spare'
        B.text(bell, x, y - 1.9, 0.9, 'left', angle=90)        # above the pin, clear of the tracks, reading upwards
    B.text('SOLENOIDS', x + 2.2, y, 0.9, 'left')               # right of the last pin
    x, y = B.pad('J2', '1')
    B.text('SOL. GND', x - 2.54, y + 6.6, 0.9, 'center')
    x, y = B.pad('J4', '1')
    B.text('GND', x, y - 6.7, 0.9, 'center')
    B.text('+12V', x + 5.08, y - 6.7, 0.9, 'center')
    x, y = B.pad('PS1', '1')
    B.text('12V > 5V', x + design.BUCK_LENGTH / 2, y + design.BUCK_WIDTH + 3.2, 0.9, 'center')


if __name__ == '__main__':
    main()
