#!/usr/bin/env python3
"""Turn a texture photo into a graphic, traced version for --backdrop: the luminance is blurred, posterised into flat
tone bands and every band edge is drawn as a crisp contour line (topographic / line-art look).

  python3 scripts/video/trace_backdrop.py IN.png OUT.png [--levels 7] [--blur 2.0] [--scale 3] [--line 2]
"""
import argparse
import cv2, numpy as np

p = argparse.ArgumentParser()
p.add_argument("input"); p.add_argument("output")
p.add_argument("--levels", type=int, default=7); p.add_argument("--blur", type=float, default=2.0)
p.add_argument("--palette", choices=["teal", "ui"], default="ui", help="ui = the grey blue of the Elements UI (ElementsUI.h)")
p.add_argument("--scale", type=float, default=3.0); p.add_argument("--line", type=int, default=2)
a = p.parse_args()

im = cv2.imread(a.input, cv2.IMREAD_COLOR)
im = cv2.resize(im, None, fx=a.scale, fy=a.scale, interpolation=cv2.INTER_CUBIC)
g = cv2.cvtColor(im, cv2.COLOR_BGR2GRAY).astype(np.float32) / 255
g = cv2.GaussianBlur(g, (0, 0), a.blur * a.scale)
lo, hi = np.percentile(g, 1), np.percentile(g, 99)
g = np.clip((g - lo) / (hi - lo), 0, 1)
q = np.minimum((g * a.levels).astype(int), a.levels - 1)          # flat tone bands 0..levels-1

# RGB: (darkest fill, brightest fill, line colour)
PAL = {"teal": ((10, 30, 28), (20, 120, 100), (60, 235, 190)),
       "ui": ((13, 17, 23), (46, 64, 84), (111, 140, 168))}      # ui: bg0 -> between border/mid, lines a lighter mid #4a6075
dark, fillhi, bright = (np.array(c, float) for c in PAL[a.palette])
tone = (q / (a.levels - 1))[..., None] ** 1.6
out = (dark + (fillhi - dark) * tone).astype(np.uint8)
out = cv2.cvtColor(out, cv2.COLOR_RGB2BGR)
for k in range(1, a.levels):                                       # contour at every band boundary
    mask = (q >= k).astype(np.uint8) * 255
    cs, _ = cv2.findContours(mask, cv2.RETR_LIST, cv2.CHAIN_APPROX_NONE)
    cs = [c for c in cs if len(c) > 40 * a.scale]                  # drop speckle
    cv2.drawContours(out, cs, -1, tuple(int(v) for v in bright[::-1] * (0.45 + 0.55 * k / a.levels)), a.line, cv2.LINE_AA)
cv2.imwrite(a.output, out)
print("wrote", a.output, out.shape[1], "x", out.shape[0])
