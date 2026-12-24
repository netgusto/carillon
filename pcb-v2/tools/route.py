"""A small two-layer grid router for the thin tracks of the carillon board.

Everything on the board is given to it as an obstacle with a net. To route a net it marks the
cells too close to other nets, then searches the cheapest path (A*, with a cost for bends, for
the bottom layer and for vias) from what is already connected to the nearest pad left.
Lengths in mm. Layer 0 is the top, 1 the bottom.
"""
import heapq
import math

import numpy as np

DIRS = [(1, 0), (1, 1), (0, 1), (-1, 1), (-1, 0), (-1, -1), (0, -1), (1, -1)]
SQ2 = math.sqrt(2)


class Router:
    def __init__(self, width, height, pitch=0.635, edge=0.6, via_dia=0.8, via_cost=10.0,
                 bottom_factor=1.25, slack=0.03):
        self.pitch = pitch
        self.nx = int(round(width / pitch)) + 1
        self.ny = int(round(height / pitch)) + 1
        self.w, self.h = width, height
        self.edge = edge
        self.via_dia = via_dia
        self.via_cost = via_cost
        self.bottom_factor = bottom_factor
        self.slack = slack
        self.boxes = []      # (net, layers, cx, cy, a, b, r): rectangle half sizes a, b grown by r
        self.segs = []       # (net, layer, x1, y1, x2, y2, r)
        self.keepouts = []   # (x1, y1, x2, y2)
        self.tree = {}       # net -> set of (layer, ix, iy) already joined together
        self.thru = {}       # net -> set of (ix, iy) where a through-hole pad of the net sits
        gx = np.arange(self.nx) * pitch
        gy = np.arange(self.ny) * pitch
        self.X, self.Y = np.meshgrid(gx, gy, indexing='ij')

    # ------------------------------------------------------------ what is on the board
    def cell(self, x, y):
        return int(round(x / self.pitch)), int(round(y / self.pitch))

    def add_pad(self, net, x, y, w, h, shape, layers=(0, 1)):
        if shape == 'circle':
            a = b = 0.0
            r = w / 2
        elif shape == 'oval':
            r = min(w, h) / 2
            a, b = w / 2 - r, h / 2 - r
        else:
            a, b, r = w / 2, h / 2, 0.0
        self.boxes.append((net, tuple(layers), x, y, a, b, r))

    def add_track(self, net, layer, x1, y1, x2, y2, width):
        self.segs.append((net, layer, x1, y1, x2, y2, width / 2))

    def add_via(self, net, x, y, dia=None):
        self.boxes.append((net, (0, 1), x, y, 0.0, 0.0, (dia or self.via_dia) / 2))

    def add_keepout(self, x1, y1, x2, y2):
        self.keepouts.append((x1, y1, x2, y2))

    def join(self, net, layer, x1, y1, x2, y2):
        """Declare a hand-drawn track of the net as part of its connected tree."""
        n = max(1, int(round(math.hypot(x2 - x1, y2 - y1) / self.pitch)))
        t = self.tree.setdefault(net, set())
        for i in range(n + 1):
            ix, iy = self.cell(x1 + (x2 - x1) * i / n, y1 + (y2 - y1) * i / n)
            t.add((layer, ix, iy))

    # ------------------------------------------------------------ blocked cells
    def blocked(self, net, margin):
        """Cells where the centre of a track of this net may not be, per layer.

        margin: half the track width plus the clearance."""
        B = np.zeros((2, self.nx, self.ny), dtype=bool)
        p = self.pitch
        m = margin + self.slack
        e = self.edge + margin
        B[:, self.X < e] = True
        B[:, self.X > self.w - e] = True
        B[:, self.Y < e] = True
        B[:, self.Y > self.h - e] = True
        for x1, y1, x2, y2 in self.keepouts:
            B[:, (self.X > x1 - margin) & (self.X < x2 + margin) & (self.Y > y1 - margin) & (self.Y < y2 + margin)] = True

        def window(xa, xb, ya, yb):
            i0 = max(0, int(math.floor(xa / p)))
            i1 = min(self.nx, int(math.ceil(xb / p)) + 1)
            j0 = max(0, int(math.floor(ya / p)))
            j1 = min(self.ny, int(math.ceil(yb / p)) + 1)
            return slice(i0, i1), slice(j0, j1)

        for onet, layers, cx, cy, a, b, r in self.boxes:
            if onet is not None and onet == net:
                continue
            reach = r + m
            sx, sy = window(cx - a - reach, cx + a + reach, cy - b - reach, cy + b + reach)
            dx = np.maximum(np.abs(self.X[sx, sy] - cx) - a, 0)
            dy = np.maximum(np.abs(self.Y[sx, sy] - cy) - b, 0)
            hit = dx * dx + dy * dy < reach * reach
            for layer in layers:
                B[layer, sx, sy] |= hit
        for onet, layer, x1, y1, x2, y2, r in self.segs:
            if onet == net:
                continue
            reach = r + m
            sx, sy = window(min(x1, x2) - reach, max(x1, x2) + reach, min(y1, y2) - reach, max(y1, y2) + reach)
            px, py = self.X[sx, sy] - x1, self.Y[sx, sy] - y1
            vx, vy = x2 - x1, y2 - y1
            L2 = vx * vx + vy * vy
            t = np.clip((px * vx + py * vy) / L2, 0, 1) if L2 else 0
            ddx, ddy = px - t * vx, py - t * vy
            B[layer, sx, sy] |= ddx * ddx + ddy * ddy < reach * reach
        return B

    # ------------------------------------------------------------ routing
    def route_net(self, net, pads, width, clearance, via_ok=True):
        """pads: [(x, y, layers)]. Returns (tracks [(layer, x1, y1, x2, y2)], vias [(x, y)]), or
        raises if a pad cannot be reached."""
        p = self.pitch
        B = self.blocked(net, width / 2 + clearance)
        V = self.blocked(net, self.via_dia / 2 + clearance)
        Vany = V[0] | V[1]
        tree = self.tree.setdefault(net, set())
        thru = self.thru.setdefault(net, set())
        exact = {}
        todo = []
        for x, y, layers in pads:
            c = self.cell(x, y)
            exact[c] = (x, y)
            for layer in layers:
                B[layer, c[0], c[1]] = False
            if len(layers) == 2:
                thru.add(c)
            todo.append((c, tuple(layers)))
        for layer, ix, iy in tree:
            B[layer, ix, iy] = False
        if not tree:
            c, layers = todo.pop(0)
            for layer in layers:
                tree.add((layer, c[0], c[1]))
        tracks, vias = [], []
        while todo:
            # pads already on the tree need nothing
            todo = [(c, ls) for c, ls in todo if not any((l, c[0], c[1]) in tree for l in ls)] or []
            if not todo:
                break
            tx = np.array([(ix, iy) for _, ix, iy in tree])

            def gap(item):
                c = item[0]
                d = np.abs(tx - np.array(c))
                return float(np.min(np.maximum(d[:, 0], d[:, 1])))
            todo.sort(key=gap)
            (gxc, gyc), glayers = todo.pop(0)
            path = self._search(B, Vany, tree, thru, (gxc, gyc), glayers, via_ok)
            if path is None:
                raise RuntimeError(f'{net}: no path to pad at {exact[(gxc, gyc)]}')
            # the pad itself is now part of the tree, on every layer it has
            for layer in glayers:
                tree.add((layer, gxc, gyc))
            pts = []
            for k, (layer, ix, iy) in enumerate(path):
                tree.add((layer, ix, iy))
                if k and path[k - 1][0] != layer:
                    if (ix, iy) not in thru:
                        vias.append((ix * p, iy * p))
                        self.add_via(net, ix * p, iy * p)
                    tree.add((path[k - 1][0], ix, iy))
                    self._emit(net, pts, width, tracks, exact)
                    pts = []
                pts.append((layer, ix, iy))
            self._emit(net, pts, width, tracks, exact)
        return tracks, vias

    def _emit(self, net, pts, width, tracks, exact):
        """Turn a run of cells on one layer into straight segments."""
        if len(pts) < 2:
            return
        layer = pts[0][0]
        p = self.pitch
        xy = [exact.get((ix, iy), (ix * p, iy * p)) if k in (0, len(pts) - 1) else (ix * p, iy * p)
              for k, (_, ix, iy) in enumerate(pts)]
        cells = [(ix, iy) for _, ix, iy in pts]
        start = 0
        for k in range(1, len(cells)):
            last = k == len(cells) - 1
            if not last:
                d1 = (cells[k][0] - cells[k - 1][0], cells[k][1] - cells[k - 1][1])
                d2 = (cells[k + 1][0] - cells[k][0], cells[k + 1][1] - cells[k][1])
                if d1 == d2:
                    continue
            x1, y1 = xy[start]
            x2, y2 = xy[k]
            tracks.append((layer, x1, y1, x2, y2))
            self.add_track(net, layer, x1, y1, x2, y2, width)
            start = k

    def _search(self, B, Vany, tree, thru, goal, glayers, via_ok):
        p = self.pitch
        gx, gy = goal
        best = {}
        heap = []

        def h(ix, iy):
            dx, dy = abs(ix - gx), abs(iy - gy)
            return p * (max(dx, dy) + (SQ2 - 1) * min(dx, dy))

        for layer, ix, iy in tree:
            s = (layer, ix, iy, 8)
            best[s] = 0.0
            heapq.heappush(heap, (h(ix, iy), 0.0, s))
        prev = {}
        end = None
        while heap:
            f, g, s = heapq.heappop(heap)
            if best.get(s, 1e18) < g - 1e-9:
                continue
            layer, ix, iy, d = s
            if (ix, iy) == goal and layer in glayers:
                end = s
                break
            factor = self.bottom_factor if layer == 1 else 1.0
            for nd, (dx, dy) in enumerate(DIRS):
                if d != 8:
                    turn = min((nd - d) % 8, (d - nd) % 8)
                    if turn > 2:
                        continue
                else:
                    turn = 0
                jx, jy = ix + dx, iy + dy
                if not (0 <= jx < self.nx and 0 <= jy < self.ny) or B[layer, jx, jy]:
                    continue
                if dx and dy and (B[layer, jx, iy] or B[layer, ix, jy]):
                    continue
                step = p * (SQ2 if dx and dy else 1.0) * factor + (0.0, 0.4, 2.0)[turn]
                ns = (layer, jx, jy, nd)
                ng = g + step
                if ng < best.get(ns, 1e18) - 1e-9:
                    best[ns] = ng
                    prev[ns] = s
                    heapq.heappush(heap, (ng + h(jx, jy), ng, ns))
            # change layer
            free = (ix, iy) in thru
            if free or (via_ok and not Vany[ix, iy]):
                other = 1 - layer
                if not B[other, ix, iy]:
                    ns = (other, ix, iy, 8)
                    ng = g + (0.0 if free else self.via_cost)
                    if ng < best.get(ns, 1e18) - 1e-9:
                        best[ns] = ng
                        prev[ns] = s
                        heapq.heappush(heap, (ng + h(ix, iy), ng, ns))
        if end is None:
            return None
        path = []
        s = end
        while True:
            path.append(s[:3])
            if s not in prev:
                break
            s = prev[s]
        path.reverse()
        # drop repeated cells left by the direction bookkeeping
        out = [path[0]]
        for c in path[1:]:
            if c != out[-1]:
                out.append(c)
        return out
