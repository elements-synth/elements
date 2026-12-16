#!/usr/bin/env python3
"""Make a vertical 1080x1920 Short / TikTok from a raw Elements screen capture.

Layout: logo + hook text on top, the 3D viewport (with its side panel and light bar) enlarged in the middle,
the live SPECTRUM, OSC A and OSC B displays stacked underneath like in the plugin. No intro card and no fade-out, so the clip loops cleanly.
The subtitle stays to the end unless --end-text is given (then it cross-fades to it 3 s before the fade to black).

  python3 make_short.py IN.mp4 OUT.mp4 --preset deform|rotate --title "Line 1|Line 2" --subtitle "..." \
      [--end-text "..."] [--fonts DIR] [--logo PNG] [--crf 15]

Crop boxes are in capture pixels (x, y, w, h) for the Nov 2026 captures and the Dec 2026 preset edit; add a preset for new captures.
"""
import argparse, os, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFont

W, H = 1080, 1920
BG = (12, 15, 20)
PRESETS = {  # viewport, spectrum, OSC A, OSC B boxes (all in capture pixels)
    "deform": dict(view=(8, 78, 1010, 925), spec=(1042, 96, 381, 60), oscA=(1042, 185, 381, 60), oscB=(1042, 272, 381, 60)),
    "rotate": dict(view=(8, 102, 987, 903), spec=(1018, 121, 370, 60), oscA=(1018, 208, 370, 60), oscB=(1018, 292, 370, 60)),
    # Dec 2026 preset takes after the Presets-video crop (title bar removed, scaled to 1428x1080)
    "presets": dict(view=(8, 81, 1010, 924), spec=(1037, 99, 384, 64), oscA=(1037, 188, 384, 64), oscB=(1037, 274, 384, 64)),
    # Dec 2026 raw .mov window capture, 2236x1742 (v1.0.2, Modulation Short)
    "modulate": dict(view=(39, 174, 1549, 1416), spec=(1620, 201, 591, 99), oscA=(1620, 337, 591, 99), oscB=(1620, 470, 591, 99)),
}
LOGO_Y, LOGO_W = 90, 480
GAP_LOGO_TITLE, GAP_TITLE_SUB, GAP_SUB_VIEW = 30, 10, 38
LABEL_H, LABEL_GAP, ROW_GAP = 18, 4, 12
COL_W = 930  # width of viewport and of the display stack (centred)


def text_png(path, lines, font, fill, spacing):
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    y = 0
    for ln in lines:
        w = d.textlength(ln, font=font)
        d.text(((W - w) / 2, y), ln, font=font, fill=fill)
        y += spacing
    im.crop((0, 0, W, max(y, 1))).save(path)
    return y


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("inp"); ap.add_argument("out")
    ap.add_argument("--preset", required=True, choices=PRESETS)
    ap.add_argument("--title", required=True, help="use | for a line break")
    ap.add_argument("--subtitle", default="")
    ap.add_argument("--end-text", default="", help='optional end card that replaces the subtitle 3 s before the fade; default "" keeps the subtitle to the end (user preference since Dec 2026)')
    ap.add_argument("--fade-start", type=float, required=True, help="second where the fade to black begins; the clip ends when it completes")
    ap.add_argument("--fade-secs", type=float, default=2.5)
    ap.add_argument("--fonts", default="Source")
    ap.add_argument("--logo", default="Source/elements-logo.png")
    ap.add_argument("--crf", type=int, default=15)
    a = ap.parse_args()
    p = PRESETS[a.preset]
    tmp = tempfile.mkdtemp()

    bold = ImageFont.truetype(os.path.join(a.fonts, "JetBrainsMono-Bold.ttf"), 42)
    reg = ImageFont.truetype(os.path.join(a.fonts, "JetBrainsMono-Regular.ttf"), 25)
    lab = ImageFont.truetype(os.path.join(a.fonts, "JetBrainsMono-Regular.ttf"), 16)

    # static background: plugin-dark gradient + logo + title + thin accent rules framing the viewport
    bg = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(bg)
    for y in range(H):
        t = abs(y - 950) / 950
        c = tuple(int(BG[i] + (6, 8, 14)[i] * (1 - t)) for i in range(3))
        d.line([(0, y), (W, y)], fill=c)
    logo = Image.open(a.logo).convert("RGBA")
    logo = logo.crop(logo.getbbox())  # trim transparent padding so the spacing below is exact
    logo = logo.resize((LOGO_W, round(logo.height * LOGO_W / logo.width)), Image.LANCZOS)
    bg.paste(logo, ((W - LOGO_W) // 2, LOGO_Y), logo)
    title_y = LOGO_Y + logo.height + GAP_LOGO_TITLE
    ttl = os.path.join(tmp, "title.png")
    th = text_png(ttl, a.title.split("|"), bold, (232, 236, 244, 255), 54)
    tim = Image.open(ttl)
    bg.paste(tim, (0, title_y), tim)
    vw, vh = p["view"][2], p["view"][3]
    out_vh = round(vh * COL_W / vw)
    col_x = (W - COL_W) // 2
    sub_y = title_y + th + GAP_TITLE_SUB
    view_y = sub_y + 34 + GAP_SUB_VIEW
    # displays: spectrum, OSC A, OSC B stacked at the viewport width
    sx, sy, sw, sh = p["spec"]
    disp_w = COL_W; disp_h = round(sh * disp_w / sw)
    ys = []
    y = view_y + out_vh + 14
    for txt in ("SPECTRUM", "OSC A", "OSC B"):
        tw = d.textlength(txt, font=lab)
        d.text(((W - tw) / 2, y), txt, font=lab, fill=(88, 104, 126))
        y += LABEL_H + LABEL_GAP
        ys.append(y)
        y += disp_h + ROW_GAP
    spec_y, osc_a_y, osc_b_y = ys
    bg_path = os.path.join(tmp, "bg.png"); bg.save(bg_path)

    sub_path = os.path.join(tmp, "sub.png"); text_png(sub_path, [a.subtitle], reg, (150, 175, 198, 255), 40)
    end_path = os.path.join(tmp, "end.png"); text_png(end_path, [a.end_text], reg, (150, 175, 198, 255), 40)

    dur = float(subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", a.inp],
                               capture_output=True, text=True).stdout)
    es = max(0.0, a.fade_start - 3.0) if a.end_text else dur  # end card cross-fades in 3 s before the fade to black
    out_dur = min(dur, a.fade_start + a.fade_secs)
    vx, vy, _, _ = p["view"]
    ax, ay, aw, ah = p["oscA"]; bx, by, bw, bh = p["oscB"]
    fc = (
        f"[0:v]split=4[a][b][c][e];"
        f"[a]crop={vw}:{vh}:{vx}:{vy},scale={COL_W}:{out_vh}:flags=lanczos[view];"
        f"[b]crop={sw}:{sh}:{sx}:{sy},scale={disp_w}:{disp_h}:flags=lanczos[spec];"
        f"[c]crop={aw}:{ah}:{ax}:{ay},scale={disp_w}:{disp_h}:flags=lanczos[oa];"
        f"[e]crop={bw}:{bh}:{bx}:{by},scale={disp_w}:{disp_h}:flags=lanczos[ob];"
        f"[1:v][view]overlay={col_x}:{view_y}[s0];"
        f"[s0][spec]overlay={col_x}:{spec_y}[s1];"
        f"[s1][oa]overlay={col_x}:{osc_a_y}[s1b];"
        f"[s1b][ob]overlay={col_x}:{osc_b_y}[s2];"
        f"[2:v]format=rgba,fade=t=out:st={es}:d=0.6:alpha=1[sub];"
        f"[3:v]format=rgba,fade=t=in:st={es + 0.3}:d=0.6:alpha=1[end];"
        f"[s2][sub]overlay=0:{sub_y}:shortest=0[s3];"
        f"[s3][end]overlay=0:{sub_y},fade=t=out:st={a.fade_start}:d={a.fade_secs}:color=black,format=yuv420p[v];"
        f"[0:a]afade=t=out:st={a.fade_start}:d={a.fade_secs}[aout]"
    )
    cmd = ["ffmpeg", "-v", "error", "-y", "-i", a.inp,
           "-loop", "1", "-framerate", "60", "-t", f"{dur}", "-i", bg_path,
           "-loop", "1", "-framerate", "60", "-t", f"{dur}", "-i", sub_path,
           "-loop", "1", "-framerate", "60", "-t", f"{dur}", "-i", end_path,
           "-filter_complex", fc, "-map", "[v]", "-map", "[aout]",
           "-c:v", "libx264", "-preset", "slow", "-crf", str(a.crf), "-tune", "grain", "-profile:v", "high",
           "-r", "60", "-c:a", "aac", "-b:a", "256k", "-movflags", "+faststart", "-t", f"{out_dur}", a.out]
    subprocess.run(cmd, check=True)
    print("wrote", a.out, f"{out_dur:.2f}s")


if __name__ == "__main__":
    main()
