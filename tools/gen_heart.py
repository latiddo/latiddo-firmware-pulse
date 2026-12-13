#!/usr/bin/env python3
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
# Copyright (c) 2026 Latiddo (hola@latiddo.com)
"""Generate LatiddoPulse/logo_heart.h: the Latiddo heart as 4 bpp bitmaps in PROGMEM.

The ESP32 does not rasterise curves: this script renders the logo once (Python standard
library only, 4x4 supersampling for smooth edges) and writes palette bitmaps that the
firmware pushes with tft.pushImage(..., bpp8=false, cmap).

  - Boot: HEART_BOOT_FRAMES frames of the heart with two open eyes, scaled for the beat.
    All frames share one size (the largest) with black margins, so each frame covers the
    previous one completely: no clearing, no flicker.
  - Done (Focus): a small heart with a wink (right eye = arc "M89 48 Q96 34 103 48").
  - Night mode, at the boot size (same as boot frame 0, so they replace each other without
    clearing): asleep (both eyes closed = two short lines) and the morning wink.

Logo geometry (SVG, viewBox "14 0 132 112"):
  heart  M80 100 C26 66 18 38 38 20 C54 8 72 14 80 30 C88 14 106 8 122 20 C142 38 134 66 80 100 Z
         stroke #E69500, width 7, round; fill #0c0e1a
  eyes   rect x=58 y=34 w=12 h=22 rx=6 and rect x=90 y=34 w=12 h=22 rx=6, fill #7df0ff

Usage: python tools/gen_heart.py   (writes LatiddoPulse/logo_heart.h)
"""
from pathlib import Path
import math

OUT = Path(__file__).resolve().parent.parent / "LatiddoPulse" / "logo_heart.h"

BLACK = (0, 0, 0)
FILL = (0x0C, 0x0E, 0x1A)
AMBER = (0xE6, 0x95, 0x00)
CYAN = (0x7D, 0xF0, 0xFF)

VB_X, VB_Y, VB_W, VB_H = 14, 0, 132, 112
CX, CY = VB_X + VB_W / 2, VB_Y + VB_H / 2      # the heart scales around the viewBox centre
STROKE_R = 3.5                                  # half of stroke-width 7
WINK_R = 3.0                                    # half of stroke-width 6

BOOT_SCALE = 0.86                               # px per viewBox unit at rest (~114 px wide)
BOOT_STEPS = [1.00, 1.03, 1.06, 1.09, 1.12]     # beat: frame i = BOOT_SCALE * BOOT_STEPS[i]
WINK_SCALE = 0.50                               # Done screen (~66 px wide)
SS = 4                                          # supersampling per axis


def cubic(p0, p1, p2, p3, n=48):
    pts = []
    for i in range(n + 1):
        t = i / n
        a, b, c, d = (1 - t) ** 3, 3 * (1 - t) ** 2 * t, 3 * (1 - t) * t * t, t ** 3
        pts.append((a * p0[0] + b * p1[0] + c * p2[0] + d * p3[0],
                    a * p0[1] + b * p1[1] + c * p2[1] + d * p3[1]))
    return pts


def quad(p0, p1, p2, n=24):
    pts = []
    for i in range(n + 1):
        t = i / n
        a, b, c = (1 - t) ** 2, 2 * (1 - t) * t, t * t
        pts.append((a * p0[0] + b * p1[0] + c * p2[0], a * p0[1] + b * p1[1] + c * p2[1]))
    return pts


HEART = []
for seg in [((80, 100), (26, 66), (18, 38), (38, 20)),
            ((38, 20), (54, 8), (72, 14), (80, 30)),
            ((80, 30), (88, 14), (106, 8), (122, 20)),
            ((122, 20), (142, 38), (134, 66), (80, 100))]:
    pts = cubic(*seg)
    HEART.extend(pts if not HEART else pts[1:])
HEART_SEGS = list(zip(HEART, HEART[1:]))
_WINK = quad((89, 48), (96, 34), (103, 48))
WINK_SEGS = list(zip(_WINK, _WINK[1:]))
LEFT_EYE = ((64, 40), (64, 50), 6.0)            # rounded rect = capsule (segment + radius 6)
RIGHT_EYE = ((96, 40), (96, 50), 6.0)
# Closed eyes (night mode): a short horizontal line per eye, stroke-width 6, round caps
SLEEP_R = 3.0
LEFT_SHUT = ((58, 47), (70, 47))
RIGHT_SHUT = ((90, 47), (102, 47))


def seg_dist(px, py, a, b):
    ax, ay = a
    bx, by = b
    dx, dy = bx - ax, by - ay
    l2 = dx * dx + dy * dy
    t = 0.0 if l2 == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / l2))
    qx, qy = ax + t * dx - px, ay + t * dy - py
    return math.sqrt(qx * qx + qy * qy)


def poly_dist(px, py, segs):
    return min(seg_dist(px, py, a, b) for a, b in segs)


def inside(px, py):
    c = False
    for (x0, y0), (x1, y1) in HEART_SEGS:
        if (y0 > py) != (y1 > py) and px < x0 + (py - y0) * (x1 - x0) / (y1 - y0):
            c = not c
    return c


def color_at(u, v, eyes):
    """eyes: "open", "wink" (right eye = arc) or "sleep" (both closed)."""
    if poly_dist(u, v, HEART_SEGS) <= STROKE_R:
        return AMBER
    if not inside(u, v):
        return BLACK
    if eyes == "sleep":
        for a, b in (LEFT_SHUT, RIGHT_SHUT):
            if seg_dist(u, v, a, b) <= SLEEP_R:
                return CYAN
        return FILL
    if seg_dist(u, v, LEFT_EYE[0], LEFT_EYE[1]) <= LEFT_EYE[2]:
        return CYAN
    if eyes == "wink":
        if poly_dist(u, v, WINK_SEGS) <= WINK_R:
            return CYAN
    elif seg_dist(u, v, RIGHT_EYE[0], RIGHT_EYE[1]) <= RIGHT_EYE[2]:
        return CYAN
    return FILL


def mix(a, b, t):
    return tuple(a[i] * (1 - t) + b[i] * t for i in range(3))


# 16-colour palette: the 4 logo colours plus edge blends (amber over black, cyan over fill)
PALETTE = [BLACK, FILL, AMBER, CYAN]
PALETTE += [mix(BLACK, AMBER, k / 8) for k in range(1, 8)]
PALETTE += [mix(FILL, CYAN, k / 5) for k in range(1, 5)]
PALETTE += [mix(FILL, AMBER, 0.5)]
assert len(PALETTE) == 16


def nearest(c):
    return min(range(16), key=lambda i: sum((c[j] - PALETTE[i][j]) ** 2 for j in range(3)))


def render(scale, w, h, eyes):
    """w x h pixels (w even), heart centred, scale px per unit. Returns palette indices."""
    out = []
    half_px = 0.75 / scale                      # half the pixel diagonal, in units
    for py in range(h):
        for px in range(w):
            u = (px + 0.5 - w / 2) / scale + CX
            v = (py + 0.5 - h / 2) / scale + CY
            # Far from every edge: one sample is enough
            d = poly_dist(u, v, HEART_SEGS)
            edge = abs(d - STROKE_R) < half_px or d < half_px
            if eyes == "sleep":
                for a, b in (LEFT_SHUT, RIGHT_SHUT):
                    if abs(seg_dist(u, v, a, b) - SLEEP_R) < half_px:
                        edge = True
            else:
                for a, b, r in (LEFT_EYE, RIGHT_EYE):
                    if abs(seg_dist(u, v, a, b) - r) < half_px:
                        edge = True
            if eyes == "wink" and abs(poly_dist(u, v, WINK_SEGS) - WINK_R) < half_px:
                edge = True
            if not edge:
                out.append(nearest(color_at(u, v, eyes)))
                continue
            acc = [0.0, 0.0, 0.0]
            for sy in range(SS):
                for sx in range(SS):
                    su = (px + (sx + 0.5) / SS - w / 2) / scale + CX
                    sv = (py + (sy + 0.5) / SS - h / 2) / scale + CY
                    c = color_at(su, sv, eyes)
                    for j in range(3):
                        acc[j] += c[j]
            out.append(nearest(tuple(a / (SS * SS) for a in acc)))
    return out


def pack(idx, w, h):
    data = bytearray()
    for y in range(h):
        row = idx[y * w:(y + 1) * w]
        for x in range(0, w, 2):
            data.append((row[x] << 4) | row[x + 1])   # high nibble = left pixel (TFT_eSPI)
    return data


def size_for(scale):
    w = int(math.ceil((VB_W + 2 * STROKE_R) * scale)) + 2
    h = int(math.ceil((VB_H + 2 * STROKE_R) * scale)) + 2
    return w + (w & 1), h


def rgb565(c):
    r, g, b = (int(round(x)) for x in c)
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def c_array(name, data, indent="  "):
    lines = []
    for i in range(0, len(data), 24):
        lines.append(indent + ",".join("0x%02X" % b for b in data[i:i + 24]) + ",")
    return lines


def main():
    bw, bh = size_for(BOOT_SCALE * max(BOOT_STEPS))
    frames = [pack(render(BOOT_SCALE * s, bw, bh, "open"), bw, bh) for s in BOOT_STEPS]
    ww, wh = size_for(WINK_SCALE)
    wink = pack(render(WINK_SCALE, ww, wh, "wink"), ww, wh)
    sleep = pack(render(BOOT_SCALE, bw, bh, "sleep"), bw, bh)
    wink_big = pack(render(BOOT_SCALE, bw, bh, "wink"), bw, bh)

    L = []
    L.append("// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0")
    L.append("// Copyright (c) 2026 Latiddo (hola@latiddo.com)")
    L.append("// GENERADO por tools/gen_heart.py: no editar a mano.")
    L.append("// Corazón del logo Latiddo en 4 bpp (16 colores, nibble alto = píxel izquierdo), para")
    L.append("// tft.pushImage(x, y, w, h, datos, false, HEART_PAL).")
    L.append("#pragma once")
    L.append("#include <Arduino.h>")
    L.append("")
    L.append("// Paleta RGB565: negro, relleno #0c0e1a, ámbar #E69500, cian #7df0ff y mezclas de borde")
    L.append("static uint16_t HEART_PAL[16] = {")
    L.append("  " + ", ".join("0x%04X" % rgb565(c) for c in PALETTE))
    L.append("};")
    L.append("")
    L.append("// Arranque: dos ojos abiertos; un fotograma por escala del latido (%s), todos" %
             ", ".join("%.2f" % s for s in BOOT_STEPS))
    L.append("// del mismo tamaño y con márgenes negros: cada uno tapa al anterior sin borrar.")
    L.append("static const int HEART_BOOT_W = %d, HEART_BOOT_H = %d, HEART_BOOT_FRAMES = %d;" %
             (bw, bh, len(frames)))
    L.append("static const uint8_t HEART_BOOT[%d][%d] PROGMEM = {" % (len(frames), len(frames[0])))
    for f in frames:
        L.append("  {")
        L.extend(c_array("", f, "    "))
        L.append("  },")
    L.append("};")
    L.append("")
    L.append("// Focus, pantalla final: corazón pequeño con guiño (ojo derecho = arco)")
    L.append("static const int HEART_WINK_W = %d, HEART_WINK_H = %d;" % (ww, wh))
    L.append("static const uint8_t HEART_WINK[%d] PROGMEM = {" % len(wink))
    L.extend(c_array("", wink))
    L.append("};")
    L.append("")
    L.append("// Modo noche, al tamaño del arranque (HEART_BOOT_W x HEART_BOOT_H, como HEART_BOOT[0]): se")
    L.append("// sustituyen entre sí sin borrar. Dormido: ojos cerrados (dos rayitas). Guiño: al despertar.")
    L.append("static const uint8_t HEART_SLEEP[%d] PROGMEM = {" % len(sleep))
    L.extend(c_array("", sleep))
    L.append("};")
    L.append("static const uint8_t HEART_WINK_BIG[%d] PROGMEM = {" % len(wink_big))
    L.extend(c_array("", wink_big))
    L.append("};")
    OUT.write_text("\n".join(L) + "\n", encoding="utf-8", newline="\n")
    print("%s: boot %dx%d x%d (%d bytes), wink %dx%d (%d bytes), sleep + wink_big %d bytes" %
          (OUT.name, bw, bh, len(frames), sum(len(f) for f in frames), ww, wh, len(wink),
           len(sleep) + len(wink_big)))


if __name__ == "__main__":
    main()
