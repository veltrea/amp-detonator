#!/usr/bin/env python3
"""Draws the Detonator screen art into ../assets/ (needs Pillow: pip install pillow).

    panel.png   1280 x 628  the AMP page: the front of a high-gain amp head. Black tolex round the edge,
                            dark grille cloth at the top with the name "Detonator" as a white raised script
                            straight on the cloth (no maker's logo, no name plate), a white piping line, and a brushed gold control panel with black printing:
                            an INPUT jack on the left, seven knob names, and a red pilot lamp on the right.
    back.png    1280 x 628  the CAB page: brushed gold panel matching the front, with PREAMP and CABINET
                            sections, dark glass folder/cabinet windows, and knob scales.
    step3.png   120 x 244 per frame, 3 frames  Prev / Next push buttons for stepping through cabinets.
    knob.png    120 x 120 per frame, 127 frames  the knob: black skirt with ridges, a gold cap and a white line,
                            turning from 7 o'clock to 5 o'clock.

The positions match ui.json (a "free" page, top left corners). Rerun after moving anything.
Also writes ../build/ui-preview-*.png (panel + knobs at their default value) to check the layout by eye.
"""

import math
import os
from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "assets")
PREVIEW = os.path.join(HERE, "..", "build")

W, H = 1280, 628
KNOB = 120                    # knob frame size (ui.json "pedalKnobSize")
FRAMES = 127
SWEEP = 150.0                 # degrees each side of 12 o'clock

# AMP page: name, top left x of each knob (as in ui.json), all at KNOB_Y.
KNOB_Y = 330
AMP_KNOBS = [("GAIN", 130), ("BASS", 260), ("MIDDLE", 390), ("TREBLE", 520),
             ("PRESENCE", 680), ("SAG", 810), ("GATE", 940)]
GRILLE_BOTTOM = 196           # grille cloth from the top tolex down to here
PANEL_TOP = 214               # gold panel from here to the bottom tolex

# CAB page: brushed gold panel with PREAMP (top) and CABINET (bottom: folder/cabinet windows + Prev/Next + mode/levels).
BACK_KNOBS = [("INPUT TRIM", 120, 92), ("LOW CUT", 1040, 92), ("CAB LEVEL", 860, 452), ("OUTPUT", 1060, 452)]
BACK_SWITCHES = [(320, 116), (675, 116), (885, 300)]     # only for the preview
BACK_SECTIONS = [("PREAMP", 26), ("CABINET", 262)]
BACK_WINDOWS = [("FOLDER", (56, 332, 580, 84)), ("CABINET", (56, 462, 580, 114))]
STEP_POS = (666, 332)
STEP_W, STEP_H = 120, 244
GLASS = (16, 14, 10)
ARROW, LIT, LIT_FACE = (232, 196, 104), (255, 190, 70), (74, 56, 22, 255)

TOLEX = (16, 16, 17)
GOLD = (196, 160, 82)
INK = (24, 18, 10)
WHITE = (236, 234, 228)

FONT_BOLD = ["/System/Library/Fonts/Supplemental/Arial Bold.ttf", "/Library/Fonts/Arial Bold.ttf",
             "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"]
FONT_ITALIC = ["/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf", "/Library/Fonts/Arial Bold Italic.ttf",
               "/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf"]
# Logo: Snell Roundhand Black, a bold copperplate-style script (index 2 in the .ttc).
FONT_SCRIPT = [("/System/Library/Fonts/Supplemental/SnellRoundhand.ttc", 2),
               ("/Library/Fonts/SnellRoundhand.ttc", 2)]
LOGO = "Detonator"
LOGO_SIZE = 116               # script logo height on the grille cloth
LOGO_DEPTH = 3                # pixels of raised thickness


def font(size, paths=FONT_BOLD):
    for p in paths:
        if os.path.isfile(p):
            return ImageFont.truetype(p, size)
    return ImageFont.load_default()


def script_font(size):
    for p, index in FONT_SCRIPT:
        if os.path.isfile(p):
            return ImageFont.truetype(p, size, index=index)
    return font(size, FONT_ITALIC)   # fallback if the script font is not installed


def centred_text(d, cx, y, text, f, fill):
    tw = d.textlength(text, font=f)
    d.text((cx - tw / 2, y), text, font=f, fill=fill)


def brushed(size, colour, light, strength=0.18):
    """A metal plate with a fine horizontal brush."""
    w, h = size
    noise = Image.effect_noise((w // 3, h), 60).resize((w, h), Image.BILINEAR)
    streak = noise.filter(ImageFilter.GaussianBlur((14, 0))).point(lambda v: int(v * strength))
    img = Image.composite(Image.new("RGB", (w, h), light), Image.new("RGB", (w, h), colour), streak)
    grad = Image.linear_gradient("L").resize((w, h)).point(lambda v: int(v * 0.18))   # darker towards the bottom
    return Image.composite(Image.new("RGB", (w, h), (0, 0, 0)), img, grad)


def tolex(size):
    """Black vinyl covering with a fine pebble grain."""
    w, h = size
    grain = Image.effect_noise((w, h), 50).filter(ImageFilter.GaussianBlur(0.8)).point(lambda v: int(v * 0.22))
    return Image.composite(Image.new("RGB", (w, h), (46, 46, 48)), Image.new("RGB", (w, h), TOLEX), grain)


def screw(d, cx, cy, dark=False):
    face = (120, 120, 124) if dark else (170, 170, 174)
    d.ellipse([cx - 8, cy - 8, cx + 8, cy + 8], fill=face, outline=(50, 50, 52), width=2)
    d.line([(cx - 5, cy - 2), (cx + 5, cy + 2)], fill=(60, 60, 62), width=3)


def jack(img, cx, cy):
    d = ImageDraw.Draw(img)
    d.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], fill=(10, 10, 11))
    for k, v in enumerate((165, 210, 150, 118)):           # chrome nut
        r = 24 - k * 3
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(v, v, v + 4))
    d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=(4, 4, 5))
    d.arc([cx - 22, cy - 22, cx + 22, cy + 22], 200, 290, fill=(250, 250, 250), width=2)


def pilot_lamp(img, cx, cy):
    """A red jewel lamp in a chrome bezel, lit."""
    glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    ImageDraw.Draw(glow).ellipse([cx - 34, cy - 34, cx + 34, cy + 34], fill=(255, 40, 20, 110))
    img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(10)))
    d = ImageDraw.Draw(img)
    d.ellipse([cx - 22, cy - 22, cx + 22, cy + 22], fill=(150, 150, 154), outline=(60, 60, 62), width=2)
    d.ellipse([cx - 16, cy - 16, cx + 16, cy + 16], fill=(200, 20, 14))
    for k in range(6):                                     # jewel facets
        a = math.radians(60 * k + 30)
        d.line([(cx, cy), (cx + math.cos(a) * 15, cy + math.sin(a) * 15)], fill=(150, 10, 8), width=2)
    d.ellipse([cx - 8, cy - 11, cx + 1, cy - 4], fill=(255, 170, 150))


def tick_ring(d, cx, cy, colour):
    """Eleven short ticks round a knob, as printed on many amp panels."""
    for k in range(11):
        a = math.radians(-SWEEP + 2 * SWEEP * k / 10.0)
        sx, sy = math.sin(a), -math.cos(a)
        r0, r1 = KNOB * 0.42, KNOB * (0.49 if k in (0, 5, 10) else 0.46)
        d.line([(cx + sx * r0, cy + sy * r0), (cx + sx * r1, cy + sy * r1)], fill=colour, width=3)


def grille(img):
    """Dark basket-weave grille cloth between the top tolex and the piping."""
    top, h = 18, GRILLE_BOTTOM - 18
    cloth = Image.new("RGB", (W - 36, h), (28, 27, 26))
    d = ImageDraw.Draw(cloth)
    for y in range(0, h, 6):
        for x in range(0, W, 12):
            o = 6 if (y // 6) % 2 else 0
            d.rectangle([x + o, y, x + o + 8, y + 3], fill=(48, 46, 43))
    weave = Image.effect_noise(cloth.size, 30).convert("RGB")
    cloth = Image.blend(cloth, ImageChops.multiply(cloth, weave), 0.3)
    img.paste(cloth, (18, top))
    d = ImageDraw.Draw(img)
    # White piping round the cloth.
    d.rectangle([16, top - 2, W - 17, GRILLE_BOTTOM + 1], outline=(220, 218, 210), width=3)
    # Logo: the plugin's own name as a white raised script, straight on the dark cloth (no plate).
    logo = script_font(LOGO_SIZE)
    mask = Image.new("L", (W, H), 0)
    md = ImageDraw.Draw(mask)
    bb = md.textbbox((0, 0), LOGO, font=logo)
    x = W / 2 - (bb[0] + bb[2]) / 2
    y = (top + GRILLE_BOTTOM) / 2 - (bb[1] + bb[3]) / 2
    md.text((x, y), LOGO, font=logo, fill=255)

    def shifted(src, dx, dy):
        out = Image.new("L", src.size, 0)
        out.paste(src, (dx, dy))
        return out

    # Soft shadow cast on the cloth, down and to the right.
    cast = shifted(mask, 4, 6).filter(ImageFilter.GaussianBlur(4))
    img.paste(Image.new("RGB", (W, H), (0, 0, 0)), (0, 0), cast.point(lambda v: int(v * 0.75)))
    # Thickness of the raised letters: a darker grey side, stepped down and right.
    side = Image.new("L", (W, H), 0)
    for k in range(1, LOGO_DEPTH + 1):
        side = ImageChops.lighter(side, shifted(mask, k, k))
    img.paste(Image.new("RGB", (W, H), (118, 118, 122)), (0, 0), side)
    # White face, slightly shaded towards the bottom, with a bright edge on the top left.
    face = Image.new("RGB", (W, H), (244, 243, 238))
    shade = Image.linear_gradient("L").resize((W, H)).point(lambda v: int(v * 0.16))
    face = Image.composite(Image.new("RGB", (W, H), (196, 196, 198)), face, shade)
    img.paste(face, (0, 0), mask)
    edge = ImageChops.subtract(mask, shifted(mask, 1, 1))
    img.paste(Image.new("RGB", (W, H), (255, 255, 255)), (0, 0), edge.point(lambda v: int(v * 0.9)))



def panel():
    img = tolex((W, H)).convert("RGBA")
    grille(img)
    # Gold control panel inside the tolex.
    pw, ph = W - 36, H - PANEL_TOP - 18
    img.paste(brushed((pw, ph), GOLD, (240, 214, 150)), (18, PANEL_TOP))
    d = ImageDraw.Draw(img)
    d.rectangle([18, PANEL_TOP, W - 19, H - 19], outline=(110, 86, 40), width=2)
    d.line([(20, PANEL_TOP + 2), (W - 21, PANEL_TOP + 2)], fill=(250, 232, 180), width=2)
    for x in (40, W - 41):
        for y in (PANEL_TOP + 22, H - 40):
            screw(d, x, y)
    # Input jack on the left.
    jack(img, 70, KNOB_Y + KNOB // 2)
    d = ImageDraw.Draw(img)
    centred_text(d, 70, KNOB_Y - 34, "INPUT", font(19), INK)
    # Knob names and tick rings.
    label = font(20)
    for name, x in AMP_KNOBS:
        cx, cy = x + KNOB / 2, KNOB_Y + KNOB / 2
        tick_ring(d, cx, cy, INK)
        centred_text(d, cx, KNOB_Y - 34, name, label, INK)
    # A thin line between the preamp and the power section (where the Q-Link groups split).
    d.line([(660, KNOB_Y - 40), (660, KNOB_Y + KNOB + 40)], fill=(120, 94, 44), width=2)
    pilot_lamp(img, 1228, KNOB_Y + KNOB // 2)
    d = ImageDraw.Draw(img)
    centred_text(d, 1228, KNOB_Y - 34, "ON", font(19), INK)
    img.convert("RGB").save(os.path.join(OUT, "panel.png"))
    return img


def back():
    img = tolex((W, H)).convert("RGBA")
    # Exact same brushed gold panel as the AMP front page.
    img.paste(brushed((W - 36, H - 36), GOLD, (240, 214, 150)), (18, 18))
    d = ImageDraw.Draw(img)
    d.rectangle([18, 18, W - 19, H - 19], outline=(110, 86, 40), width=2)
    d.line([(20, 20), (W - 21, 20)], fill=(250, 232, 180), width=2)
    for x in (40, W - 41):
        for y in (40, H - 40):
            screw(d, x, y)
    head = font(22)
    for name, y in BACK_SECTIONS:
        tw = d.textlength(name, font=head)
        d.text((W / 2 - tw / 2, y), name, font=head, fill=INK)
        d.line([(60, y + 13), (W / 2 - tw / 2 - 20, y + 13)], fill=INK, width=2)
        d.line([(W / 2 + tw / 2 + 20, y + 13), (W - 60, y + 13)], fill=INK, width=2)
    label = font(19)
    for title, (x, y, w, h) in BACK_WINDOWS:
        d.text((x, y - 28), title, font=label, fill=INK)
        d.rounded_rectangle([x - 4, y - 4, x + w + 3, y + h + 3], 8, fill=(24, 20, 14))
        d.rounded_rectangle([x, y, x + w - 1, y + h - 1], 6, fill=GLASS)
    centred_text(d, STEP_POS[0] + STEP_W / 2, STEP_POS[1] - 28, "PREV / NEXT", label, INK)
    for name, x, y in BACK_KNOBS:
        cx, cy = x + KNOB / 2, y + KNOB / 2
        tick_ring(d, cx, cy, INK)
        centred_text(d, cx, y - 30, name, label, INK)
    img.convert("RGB").save(os.path.join(OUT, "back.png"))
    return img


def steps():
    """Two push buttons, up arrow (Prev) and down arrow (Next); the middle third between them is a gap."""
    s = Image.new("RGBA", (STEP_W, STEP_H * 3), (0, 0, 0, 0))
    third = STEP_H // 3
    for frame in range(3):
        f = Image.new("RGBA", (STEP_W, STEP_H), (0, 0, 0, 0))
        d = ImageDraw.Draw(f)
        for pos, tip in ((0, -1), (2, 1)):
            y0, y1 = pos * third + (4 if pos == 0 else -22), pos * third + third + (22 if pos == 0 else -4)
            lit = frame == pos
            d.rounded_rectangle([4, y0, STEP_W - 5, y1], 10, fill=(8, 8, 8, 255))
            d.rounded_rectangle([8, y0 + 4, STEP_W - 9, y1 - 4], 8, fill=LIT_FACE if lit else (34, 34, 36, 255))
            cx, cy = STEP_W / 2, (y0 + y1) / 2
            d.polygon([(cx, cy + tip * 15), (cx - 20, cy - tip * 13), (cx + 20, cy - tip * 13)], fill=LIT if lit else ARROW)
        s.paste(f, (0, frame * STEP_H))
    s.save(os.path.join(OUT, "step3.png"), optimize=True)
    return s.crop((0, STEP_H, STEP_W, STEP_H * 2))


# --------------------------------------------------------------------------------------------
# The knob
# --------------------------------------------------------------------------------------------
def knob_layers(s):
    """At s x s: (turning part, light that does not turn, shadow)."""
    c = s / 2.0
    r_skirt, r_cap = s * 0.38, s * 0.24
    turn = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(turn)
    d.ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=(20, 20, 21, 255))
    for k in range(40):                                    # ridges round the skirt
        a = 2 * math.pi * k / 40
        x0, y0 = c + math.sin(a) * r_skirt * 0.78, c - math.cos(a) * r_skirt * 0.78
        x1, y1 = c + math.sin(a) * (r_skirt - 1), c - math.cos(a) * (r_skirt - 1)
        d.line([(x0, y0), (x1, y1)], fill=(52, 52, 55, 255), width=max(3, s // 90))
    for k in range(24):                                    # gold cap, brushed in rings
        r = r_cap * (1 - k / 24.0)
        v = 0.78 + (0.08 if k % 2 else 0.0) + 0.18 * k / 24.0
        d.ellipse([c - r, c - r, c + r, c + r], fill=(int(min(255, 205 * v)), int(min(255, 165 * v)), int(min(255, 80 * v)), 255))
    d.line([(c, c - r_skirt * 0.97), (c, c - r_cap * 1.02)], fill=(250, 250, 250, 255), width=max(4, s // 32))
    light = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    lg = Image.new("L", (s, s), 0)
    ImageDraw.Draw(lg).ellipse([c - r_skirt, c - r_skirt * 1.3, c + r_skirt * 0.4, c + r_skirt * 0.2], fill=70)
    lg = lg.filter(ImageFilter.GaussianBlur(s / 14))
    m = Image.new("L", (s, s), 0)
    ImageDraw.Draw(m).ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=255)
    light.paste((255, 255, 255, 255), mask=ImageChops.multiply(lg, m))
    rim = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(rim).ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], outline=(0, 0, 0, 230), width=max(2, s // 80))
    light.alpha_composite(rim)
    shadow = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse([c - r_skirt * 1.02, c - r_skirt * 0.9, c + r_skirt * 1.1, c + r_skirt * 1.16],
                                   fill=(0, 0, 0, 160))
    return turn, light, shadow.filter(ImageFilter.GaussianBlur(s / 40))


def knob_frame(turn, light, shadow, i):
    angle = -SWEEP + 2 * SWEEP * i / (FRAMES - 1.0)
    frame = shadow.copy()
    frame.alpha_composite(turn.rotate(-angle, resample=Image.BICUBIC))
    frame.alpha_composite(light)
    return frame.resize((KNOB, KNOB), Image.LANCZOS)


def knob():
    layers = knob_layers(KNOB * 2)
    strip = Image.new("RGBA", (KNOB, KNOB * FRAMES), (0, 0, 0, 0))
    for i in range(FRAMES):
        strip.paste(knob_frame(*layers, i), (0, i * KNOB))
    strip.save(os.path.join(OUT, "knob.png"), optimize=True)
    return knob_frame(*layers, FRAMES // 2)


def preview(page, knobs, switches, name):
    """The page with knobs at noon and grey boxes where the MPC draws switches (layout check only)."""
    img = page.copy()
    for x, y in knobs:
        img.alpha_composite(KNOB_NOON, (x, y))
    d = ImageDraw.Draw(img)
    for x, y in switches:
        d.rectangle([x, y, x + 278, y + 107], outline=(60, 60, 60), width=2)
    os.makedirs(PREVIEW, exist_ok=True)
    img.convert("RGB").save(os.path.join(PREVIEW, name))


if __name__ == "__main__":
    os.makedirs(OUT, exist_ok=True)
    amp, rear, step_idle = panel(), back(), steps()
    KNOB_NOON = knob()
    preview(amp, [(x, KNOB_Y) for _n, x in AMP_KNOBS], [], "ui-preview-amp.png")
    rear_prev = rear.copy()
    rear_prev.alpha_composite(step_idle, STEP_POS)
    preview(rear_prev, [(x, y) for _n, x, y in BACK_KNOBS], BACK_SWITCHES, "ui-preview-cab.png")
    print("wrote", os.path.normpath(OUT))
