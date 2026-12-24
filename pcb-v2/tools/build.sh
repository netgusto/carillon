#!/bin/sh
# Regenerate the schematic and the board from tools/design.py, check both with KiCad and
# export the PDFs and the picture. Run from the pcb folder: tools/build.sh
# Needs kicad-cli (KiCad 10) on the PATH; the board step runs in the Python of the KiCad Flatpak.
set -e
cd "$(dirname "$0")/.."
python3 tools/gen_sch.py
tools/kpy tools/gen_pcb.py
tools/kpy tools/check_firmware.py        # the board against NOTE_PINS of ../carillon.ino
kicad-cli sch erc --severity-all --exit-code-violations -o erc.rpt carillon.kicad_sch
kicad-cli pcb drc --severity-all --schematic-parity --exit-code-violations -o drc.rpt carillon.kicad_pcb
kicad-cli sch export pdf -o schematic.pdf carillon.kicad_sch >/dev/null
kicad-cli pcb export pdf --layers "F.SilkS,F.Mask,Edge.Cuts" --mode-single --black-and-white \
    --drill-shape-opt 2 --scale 1 -o board-1to1.pdf carillon.kicad_pcb >/dev/null
kicad-cli pcb render --side top -w 2400 -h 1700 --zoom 1.35 --quality high -o board.png carillon.kicad_pcb >/dev/null
# manufacturing files: Gerber and drill, packed for upload to a board house
rm -rf fab carillon-v2-gerbers.zip && mkdir fab
kicad-cli pcb export gerbers --layers "F.Cu,B.Cu,F.SilkS,B.SilkS,F.Mask,B.Mask,Edge.Cuts" --subtract-soldermask -o fab/ carillon.kicad_pcb >/dev/null
kicad-cli pcb export drill --format excellon --drill-origin absolute --excellon-units mm -o fab/ carillon.kicad_pcb >/dev/null
(cd fab && zip -q ../carillon-v2-gerbers.zip *.g* *.drl)
rm -rf fab erc.rpt drc.rpt
echo "ok: no ERC or DRC violation"
