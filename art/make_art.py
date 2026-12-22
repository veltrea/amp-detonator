#!/usr/bin/env python3
"""Draws the Detonator screen art into ../assets/ (needs Pillow: pip install pillow).

    panel.png   1280 x 628  the AMP page: the front of a high-gain amp head. Black tolex round the edge,
                            dark grille cloth at the top with the name "Detonator" as a white raised script
                            straight on the cloth (no maker's logo, no name plate), a white piping line, and a brushed gold control panel with black printing:
                            an INPUT jack on the left, seven knob names, and a red pilot lamp on the right.
    boost.png   1280 x 628 per picture, 4 pictures  the BOOST page, one picture per Boost Type (TS9, DS-1,
                            Dist+, RAT): brushed gold panel with that booster pedal drawn on the left (body colour,
                            knobs, LED, footswitch, placed as in product photos;
                            no maker's names, logos or printed scales) and the DRIVE / TONE / LEVEL scales.
    boosttype.png 190 x 380 per frame, 5 frames  the Boost Type selector: five buttons, the chosen one lit.
    eq.png      1280 x 628  the EQ page (art/eq_art.py): brushed gold panel with the EQ lever's OFF / ON marks.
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
KNOB_Y = 274                   # raised so the Stages / Stack switches fit below the knob values
AMP_SWITCH_Y = 468
AMP_SWITCHES = []               # only for the preview
# Boost, Stages and Stack as up/down levers, like the EQ, CAB and FX pages (2026-12-23).
# assets/lever2.png is 64 x 130 a frame (2 positions); assets/lever3.png 64 x 150 (3 positions, made from
# lever2.png: the middle frame shows the lever end-on). The first choice is at the top.
# (name, position names top to bottom, x, y) as in ui.json.
AMP_LEVERS = [("BOOST", ["OFF", "ON"], 400, 466),
              ("STAGES", ["2 STAGES", "3 STAGES"], 660, 466),
              ("STACK", ["JCM800", "BASSMAN", "BAXANDALL"], 960, 456)]
# Top row: 8 knobs, GAIN..TREBLE | PRESENCE..REVERB, pitch 122, then the INPUT jack on the right.
AMP_KNOBS = [("GAIN", 100), ("BASS", 222), ("MIDDLE", 344), ("TREBLE", 466),
             ("PRESENCE", 610), ("SAG", 732), ("GATE", 854), ("REVERB", 976)]
JACK_X = 1184                  # INPUT jack on the right, clear of REVERB and the top-right screw
# Decorative Marshall JCM800 style illuminated rockers, bottom right: (legend, centre x).
ROCKERS = [("STANDBY", 110), ("POWER", 204)]   # bottom left, as on the JCM800 front panel
ROCKER_Y = 500                 # top of the rocker bezel
GRILLE_BOTTOM = 196           # grille cloth from the top tolex down to here
PANEL_TOP = 214               # gold panel from here to the bottom tolex

# CAB page: brushed gold panel with PREAMP (top) and CABINET (bottom: folder/cabinet windows + Prev/Next + mode/levels).
BACK_KNOBS = [("INPUT TRIM", 110, 92), ("OUTPUT", 330, 92)]   # HIGH CUT moved to page EQ, LOW CUT retired (2026-12-22)
BACK_SWITCHES = []               # only for the preview
# Cab Mode as an up/down lever (assets/lever2.png, 64 x 130 a frame): up IR, down EMULATED (2026-12-22).
CAB_MODE_LEVER = (968, 360)      # as in ui.json: x, y of the lever
LEVER_W, LEVER_H = 64, 130
BACK_SECTIONS = [("CABINET", 262)]

# BOOST page: brushed gold panel. Left: a picture of the chosen booster pedal (one page picture per
# Boost Type, stacked into boost.png). Middle: the Boost Type selector (a lever widget with five buttons,
# boosttype.png). Right: DRIVE, TONE, LEVEL.
BOOST_KNOBS = [("DRIVE", 690, 280), ("TONE", 870, 280), ("LEVEL", 1050, 280)]
BOOST_SWITCHES = []
BOOST_SECTIONS = [("PRE-AMP BOOSTER", 32)]
BOOST_TYPES = ["TS9", "DS-1", "Dist+", "RAT", "Eb"]      # same order as the "Boost Type" choices in src/HiGainAmp.cpp
PEDAL_CENTRE = (226, 344)                          # centre of the pedal picture
SEL_POS = (444, 160)                               # top left of the Boost Type selector (ui.json)
SEL_W, SEL_BTN = 190, 76                           # selector width, height of each of its five buttons

# FX page: brushed gold panel with BBD DELAY (top) and PLATE REVERB (bottom).
FX_KNOBS = [("TIME", 380, 64), ("FEEDBACK", 548, 64), ("TONE", 716, 64),
            ("TIME R", 380, 258), ("FEEDBACK R", 548, 258), ("CROSS", 716, 258),
            ("PRE-DELAY", 380, 452), ("DECAY", 548, 452), ("TONE", 716, 452),
            ("MIX", 1000, 452), ("MIX", 1000, 161)]
FX_SWITCHES = []                 # only for the preview
# Delay, Delay Mode and Reverb as up/down levers (assets/lever2.png), like the EQ and CAB pages (2026-12-23).
# Up is the first choice (Off / Mono), down the second (On / Stereo). (name, up mark, down mark, x, y)
FX_LEVERS = [("DELAY", "OFF", "ON", 170, 59), ("MODE", "MONO", "STEREO", 170, 253),
             ("REVERB", "OFF", "ON", 170, 447)]
FX_SECTIONS = [("STEREO DIGITAL DELAY", 64, 30), ("PLATE REVERB", 64, 424)]
BACK_WINDOWS = [("FOLDER", (56, 332, 580, 84)), ("CABINET", (56, 462, 580, 114))]
STEP_POS = (666, 332)
STEP_W, STEP_H = 120, 244
GLASS = (16, 14, 10)
ARROW, LIT, LIT_FACE = (232, 196, 104), (255, 190, 70), (74, 56, 22, 255)

TOLEX = (16, 16, 17)
GOLD = (214, 190, 132)          # pale brushed champagne gold, like the JCM800 faceplate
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
    # Cliff-style jack as on the JCM800: matte black plastic nut with a subtle bevel.
    for k, v in enumerate((26, 40, 30, 22)):
        r = 24 - k * 3
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(v, v, v + 1))
    d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=(2, 2, 3))
    d.arc([cx - 23, cy - 23, cx + 23, cy + 23], 200, 290, fill=(92, 92, 94), width=2)
    d.arc([cx - 14, cy - 14, cx + 14, cy + 14], 20, 110, fill=(12, 12, 13), width=2)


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
    img.paste(brushed((pw, ph), GOLD, (250, 238, 200)), (18, PANEL_TOP))
    d = ImageDraw.Draw(img)
    d.rectangle([18, PANEL_TOP, W - 19, H - 19], outline=(110, 86, 40), width=2)
    d.line([(20, PANEL_TOP + 2), (W - 21, PANEL_TOP + 2)], fill=(250, 232, 180), width=2)
    for x in (40, W - 41):
        for y in (PANEL_TOP + 22, H - 40):
            screw(d, x, y)
    # Input jack on the right, as on the JCM800 front panel.
    jack(img, JACK_X, KNOB_Y + KNOB // 2)
    d = ImageDraw.Draw(img)
    centred_text(d, JACK_X, KNOB_Y - 34, "INPUT", font(19), INK)
    # Knob names and tick rings.
    label = font(20)
    for name, x in AMP_KNOBS:
        cx, cy = x + KNOB / 2, KNOB_Y + KNOB / 2
        tick_ring(d, cx, cy, INK)
        centred_text(d, cx, KNOB_Y - 34, name, label, INK)
    for name, cx in ROCKERS:
        rocker(img, cx, ROCKER_Y, lit=(name != "POWER"))   # JCM800: STANDBY lit red, POWER black
        d = ImageDraw.Draw(img)
        centred_text(d, cx, ROCKER_Y - 28, name, font(17), INK)
    f = font(20)
    for name, marks, x, y in AMP_LEVERS:
        cx, cy = x + 32, y + (65 if len(marks) == 2 else 75)
        d.text((x - 24 - d.textlength(name, font=f), cy - 12), name, font=f, fill=INK)
        if len(marks) == 2:      # same places as on the EQ, CAB and FX pages
            d.text((cx + 38, cy - 50), marks[0], font=f, fill=INK)
            d.text((cx + 38, cy + 28), marks[1], font=f, fill=INK)
        else:                    # one mark at the middle of each third of the lever's height
            for k, mark in enumerate(marks):
                d.text((cx + 50, y + 25 + 50 * k - 12), mark, font=f, fill=INK)   # clear of the selection frame
    img.convert("RGB").save(os.path.join(OUT, "panel.png"))
    return img


def rocker(img, cx, top, w=66, h=84, lit=True):
    """Decorative Marshall JCM800 style rocker: black bezel; lit = glowing red face, else satin black face."""
    x0, y0, x1, y1 = cx - w // 2, top, cx + w // 2, top + h
    if lit:
        # soft red glow spilling onto the panel
        glow = Image.new("RGBA", (W, H), (0, 0, 0, 0))
        ImageDraw.Draw(glow).rounded_rectangle([x0 - 6, y0 - 6, x1 + 6, y1 + 6], 10, fill=(255, 50, 20, 90))
        img.alpha_composite(glow.filter(ImageFilter.GaussianBlur(9)))
    d = ImageDraw.Draw(img)
    # drop shadow and black bezel with a bevel
    d.rounded_rectangle([x0 + 2, y0 + 3, x1 + 3, y1 + 4], 7, fill=(60, 44, 18))
    d.rounded_rectangle([x0, y0, x1, y1], 7, fill=(14, 13, 13), outline=(4, 4, 4), width=2)
    d.line([(x0 + 6, y0 + 2), (x1 - 6, y0 + 2)], fill=(70, 68, 66), width=2)
    d.line([(x0 + 2, y0 + 6), (x0 + 2, y1 - 6)], fill=(55, 53, 52), width=2)
    # rocker face: vertical red gradient, brighter toward the lit lower half
    ix0, iy0, ix1, iy1 = x0 + 8, y0 + 8, x1 - 8, y1 - 8
    face = Image.new("RGBA", (ix1 - ix0, iy1 - iy0))
    fd = ImageDraw.Draw(face)
    fh = iy1 - iy0
    for y in range(fh):
        t = y / max(1, fh - 1)
        if lit:
            col = (int(120 + 120 * t), int(8 + 22 * t), int(6 + 8 * t), 255)
        else:
            v = int(44 - 14 * t)                           # satin black, slightly lighter at the top
            col = (v, v, v + 1, 255)
        fd.line([(0, y), (face.size[0], y)], fill=col)
    mask = Image.new("L", face.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, face.size[0] - 1, fh - 1], 4, fill=255)
    img.paste(face, (ix0, iy0), mask)
    d = ImageDraw.Draw(img)
    # bevel: highlight on the top edge, shadow at the bottom, and the ridge across the middle of the rocker
    hi_top, sh_bot, ridge, ridge_hi, gloss = (
        ((255, 120, 90), (70, 4, 2), (90, 6, 4), (255, 110, 80), (255, 170, 140)) if lit else
        ((96, 96, 98), (8, 8, 9), (10, 10, 11), (92, 92, 95), (110, 110, 113)))
    d.line([(ix0 + 3, iy0 + 1), (ix1 - 4, iy0 + 1)], fill=hi_top, width=1)
    d.line([(ix0 + 2, iy1 - 2), (ix1 - 3, iy1 - 2)], fill=sh_bot, width=2)
    mid = (iy0 + iy1) // 2
    d.line([(ix0 + 1, mid), (ix1 - 2, mid)], fill=ridge, width=2)
    d.line([(ix0 + 1, mid + 2), (ix1 - 2, mid + 2)], fill=ridge_hi, width=1)
    # glossy highlight on the upper half
    d.rounded_rectangle([ix0 + 6, iy0 + 5, ix0 + 16, iy0 + 12], 3, fill=gloss)


def back():
    img = tolex((W, H)).convert("RGBA")
    # Exact same brushed gold panel as the AMP front page.
    img.paste(brushed((W - 36, H - 36), GOLD, (250, 238, 200)), (18, 18))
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
    lx, ly = CAB_MODE_LEVER
    lcx, lcy = lx + LEVER_W / 2, ly + LEVER_H / 2
    centred_text(d, lcx, STEP_POS[1] - 28, "CAB MODE", label, INK)
    d.text((lcx + 52, lcy - 50), "IR", font=font(20), fill=INK)
    d.text((lcx + 52, lcy + 28), "EMULATED", font=font(20), fill=INK)
    for name, x, y in BACK_KNOBS:
        cx, cy = x + KNOB / 2, y + KNOB / 2
        tick_ring(d, cx, cy, INK)
        centred_text(d, cx, y - 30, name, label, INK)
    img.convert("RGB").save(os.path.join(OUT, "back.png"))
    return img


def gold_page(filename, sections, knobs):
    """Brushed gold panel matching panel.png and back.png, with section headers and knob scales.
    sections: (name, y) for a centred heading with lines, or (name, x, y) for a small left-aligned heading."""
    img = tolex((W, H)).convert("RGBA")
    img.paste(brushed((W - 36, H - 36), GOLD, (250, 238, 200)), (18, 18))
    d = ImageDraw.Draw(img)
    d.rectangle([18, 18, W - 19, H - 19], outline=(110, 86, 40), width=2)
    d.line([(20, 20), (W - 21, 20)], fill=(250, 232, 180), width=2)
    for x in (40, W - 41):
        for y in (40, H - 40):
            screw(d, x, y)
    head = font(22)
    for sec in sections:
        if len(sec) == 2:
            name, y = sec
            tw = d.textlength(name, font=head)
            d.text((W / 2 - tw / 2, y), name, font=head, fill=INK)
            d.line([(60, y + 13), (W / 2 - tw / 2 - 20, y + 13)], fill=INK, width=2)
            d.line([(W / 2 + tw / 2 + 20, y + 13), (W - 60, y + 13)], fill=INK, width=2)
        else:
            name, x, y = sec
            d.text((x, y), name, font=head, fill=INK)
    label = font(19)
    for name, x, y in knobs:
        cx, cy = x + KNOB / 2, y + KNOB / 2
        tick_ring(d, cx, cy, INK)
        centred_text(d, cx, y - 30, name, label, INK)
    if filename:
        img.convert("RGB").save(os.path.join(OUT, filename))
    return img


def fx_page():
    """fx.png: the gold page with the lever names and their up / down marks."""
    img = gold_page(None, FX_SECTIONS, FX_KNOBS)
    d = ImageDraw.Draw(img)
    f = font(20)
    for name, up, down, x, y in FX_LEVERS:
        cx, cy = x + LEVER_W / 2, y + LEVER_H / 2
        tw = d.textlength(name, font=f)
        d.text((x - 24 - tw, cy - 12), name, font=f, fill=INK)
        d.text((cx + 38, cy - 50), up, font=f, fill=INK)
        d.text((cx + 38, cy + 28), down, font=f, fill=INK)
    img.convert("RGB").save(os.path.join(OUT, "fx.png"))
    return img


# --------------------------------------------------------------------------------------------
# The booster pedals on the BOOST page. Body colour, knobs, LED and footswitch only: no maker's
# names, logos or printed graphics (they are trademarks), so those areas stay plain body colour.
# --------------------------------------------------------------------------------------------
PX = 2          # drawn at twice the size, then reduced, for smooth edges


def pedal_knob(d, cx, cy, r, cap=(20, 20, 21), line=(236, 234, 228)):
    d.ellipse([cx - r - 3 * PX, cy - r + 1 * PX, cx + r + 3 * PX, cy + r + 6 * PX], fill=(0, 0, 0, 110))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(8, 8, 9), outline=(70, 70, 74), width=2 * PX)
    d.ellipse([cx - r * 0.72, cy - r * 0.72, cx + r * 0.72, cy + r * 0.72], fill=cap)
    d.line([(cx, cy - r * 0.95), (cx, cy - r * 0.35)], fill=line, width=3 * PX)


def pedal_led(d, cx, cy, r=6 * PX):
    d.ellipse([cx - r - 2 * PX, cy - r - 2 * PX, cx + r + 2 * PX, cy + r + 2 * PX], fill=(40, 40, 42))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(255, 52, 40))
    d.ellipse([cx - r * 0.4, cy - r * 0.6, cx + r * 0.1, cy - r * 0.1], fill=(255, 190, 180))


def stomp(d, cx, cy, r):
    """Round metal footswitch."""
    d.ellipse([cx - r * 1.5, cy - r * 1.5, cx + r * 1.5, cy + r * 1.5], fill=(150, 150, 154), outline=(60, 60, 62), width=2 * PX)
    d.ellipse([cx - r * 1.15, cy - r * 1.15, cx + r * 1.15, cy + r * 1.15], fill=(110, 110, 114))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(206, 206, 210), outline=(90, 90, 94), width=2 * PX)
    d.ellipse([cx - r * 0.7, cy - r * 0.8, cx + r * 0.1, cy - r * 0.1], fill=(236, 236, 240))


def side_jacks(d, x0, x1, y, ys=None):
    """Silver jack nuts sticking out on both sides of the box (ys: left and right heights, when they differ)."""
    for x, y in zip((x0 - 10 * PX, x1), ys or (y, y)):
        d.rounded_rectangle([x, y - 12 * PX, x + 10 * PX, y + 12 * PX], 2 * PX, fill=(150, 150, 156), outline=(80, 80, 84), width=PX)
        d.line([(x + 2 * PX, y - 8 * PX), (x + 8 * PX, y - 8 * PX)], fill=(210, 210, 216), width=2 * PX)


def body(d, w, h, colour, radius=10):
    d.rounded_rectangle([0, 0, w - 1, h - 1], radius * PX, fill=tuple(max(0, c - 60) for c in colour))
    d.rounded_rectangle([3 * PX, 2 * PX, w - 1 - 3 * PX, h - 1 - 5 * PX], (radius - 2) * PX, fill=colour)
    d.line([(radius * PX, 4 * PX), (w - radius * PX, 4 * PX)], fill=tuple(min(255, c + 50) for c in colour), width=2 * PX)


def silver_knob(d, cx, cy, r):
    """Black skirt with a silver metal cap and a black line (TS9 and DS-1, as in product photos)."""
    pedal_knob(d, cx, cy, r, cap=(196, 196, 200), line=(20, 20, 22))


def small_stomp(d, cx, cy, r):
    """Small round silver push-button footswitch (Dist+ and RAT, as in product photos)."""
    d.ellipse([cx - r * 1.45, cy - r * 1.45, cx + r * 1.45, cy + r * 1.45], fill=(70, 70, 74))
    d.ellipse([cx - r * 1.25, cy - r * 1.25, cx + r * 1.25, cy + r * 1.25], fill=(170, 170, 176))
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(214, 214, 220), outline=(110, 110, 116), width=2 * PX)
    d.ellipse([cx - r * 0.6, cy - r * 0.7, cx + r * 0.1, cy - r * 0.1], fill=(244, 244, 248))



def pfont(name, size):
    """Lettering on the pedal pictures, in faces close to the ones on the real pedals:
    'helv' / 'helvb' Helvetica (TS9, DS-1, Dist+ labels), 'narrowb' Arial Narrow Bold (RAT labels),
    'black' Arial Black (MOUSE, POSS), 'slab' Rockwell Bold (Ibanes), 'brush' Brush Script (Eb), 'futura' Futura (Distortion on the D3-1)."""
    faces = {"helv": ("/System/Library/Fonts/Helvetica.ttc", 0), "helvb": ("/System/Library/Fonts/Helvetica.ttc", 1),
             "narrowb": ("/System/Library/Fonts/Supplemental/Arial Narrow Bold.ttf", 0),
             "black": ("/System/Library/Fonts/Supplemental/Arial Black.ttf", 0),
             "slab": ("/System/Library/Fonts/Supplemental/Rockwell.ttc", 2),
             "brush": ("/System/Library/Fonts/Supplemental/Brush Script.ttf", 0),
             "futura": ("/System/Library/Fonts/Supplemental/Futura.ttc", 0)}
    path, index = faces[name]
    try:
        return ImageFont.truetype(path, size, index=index)
    except OSError:
        return font(size)

def pedal(kind):
    """One pedal seen from above, on a transparent background, at display size.
    Shapes, colours and the places of the knobs, LED and footswitch follow product photos (checked
    2026-12-22). Printed names, logos and scales are left out (trademarks)."""
    if kind == "TS9":        # light green, knobs Drive / Level high and Tone lower in the middle,
                             # black switch housing with a silver plate above a silver ribbed pedal
        w, h = 236 * PX, 400 * PX
        img = Image.new("RGBA", (w + 20 * PX, h + 20 * PX), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        body(d, w, h, (78, 192, 70))
        silver_knob(d, 60 * PX, 54 * PX, 28 * PX)
        silver_knob(d, w - 62 * PX, 54 * PX, 28 * PX)
        silver_knob(d, w / 2, 100 * PX, 25 * PX)
        f, ink = pfont("helv", 12 * PX), (24, 50, 24)
        d.text((60 * PX, 92 * PX), "DRIVE", font=f, fill=ink, anchor="mt")
        d.text((w - 62 * PX, 92 * PX), "LEVEL", font=f, fill=ink, anchor="mt")
        d.text((w / 2, 72 * PX), "TONE", font=f, fill=ink, anchor="mb")
        pedal_led(d, w / 2, 24 * PX, r=5 * PX)
        # black housing almost as wide as the box, a tall light silver plate above, the pedal below
        d.rounded_rectangle([18 * PX, 168 * PX, w - 18 * PX, h - 22 * PX], 10 * PX, fill=(20, 20, 22))
        d.rectangle([30 * PX, 180 * PX, w - 30 * PX, 250 * PX], fill=(224, 228, 238))
        d.line([(30 * PX, 181 * PX), (w - 30 * PX, 181 * PX)], fill=(246, 248, 252), width=2 * PX)
        # blue letters "Ibanes" on the plate (our own name, not the product's logo)
        d.text((w / 2, 208 * PX), "Ibanes", font=pfont("slab", 30 * PX), fill=(30, 150, 235), anchor="mm")
        d.text((w / 2, 234 * PX), "Valve Screamer", font=pfont("helv", 14 * PX), fill=(70, 72, 82), anchor="mm")
        d.rounded_rectangle([30 * PX, 264 * PX, w - 30 * PX, h - 36 * PX], 4 * PX, fill=(212, 205, 199))
        # broad horizontal bands, as the bent sheet of the pedal catches the light
        for y0, y1, c in ((268, 282, (226, 220, 215)), (300, 328, (236, 233, 230)), (344, 356, (198, 191, 186))):
            d.rectangle([32 * PX, y0 * PX, w - 32 * PX, y1 * PX], fill=c)
    elif kind == "DS-1":     # orange, knobs Tone / Dist high and Level lower in the middle, LED at the top,
                             # black rubber pad on the lower part
        w, h = 234 * PX, 410 * PX
        img = Image.new("RGBA", (w + 20 * PX, h + 20 * PX), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        body(d, w, h, (246, 122, 32))
        # knobs close together at the top: Tone left, Dist right, Level lower between them
        silver_knob(d, 60 * PX, 46 * PX, 25 * PX)
        silver_knob(d, w - 60 * PX, 46 * PX, 25 * PX)
        silver_knob(d, w / 2, 94 * PX, 21 * PX)
        f = pfont("helvb", 13 * PX)
        d.text((60 * PX, 86 * PX), "TONE", font=f, fill=(20, 20, 20), anchor="mt")
        d.text((w - 60 * PX, 86 * PX), "DIST", font=f, fill=(20, 20, 20), anchor="mt")
        d.text((w / 2, 70 * PX), "LEVEL", font=f, fill=(20, 20, 20), anchor="mb")
        pedal_led(d, w / 2, 16 * PX, r=4 * PX)
        # jack arrows and the name, between the knobs and the pad (as on the real pedal; our own
        # model name "D3-1", not the product's)
        f = pfont("helvb", 12 * PX)
        def arrow(x, y):   # a left-pointing arrow, drawn (the font has no arrow)
            d.line([(x + 3 * PX, y), (x + 14 * PX, y)], fill=(20, 20, 20), width=2 * PX)
            d.polygon([(x, y), (x + 6 * PX, y - 5 * PX), (x + 6 * PX, y + 5 * PX)], fill=(20, 20, 20))
        arrow(18 * PX, 140 * PX)
        d.text((36 * PX, 140 * PX), "OUTPUT", font=f, fill=(20, 20, 20), anchor="lm")
        arrow(w - 32 * PX, 140 * PX)
        d.text((w - 38 * PX, 140 * PX), "INPUT", font=f, fill=(20, 20, 20), anchor="rm")
        d.text((w / 2, 184 * PX), "Distortion", font=pfont("futura", 34 * PX), fill=(20, 20, 20), anchor="mm")
        d.text((w - 36 * PX, 214 * PX), "D3-1", font=pfont("helvb", 14 * PX), fill=(20, 20, 20), anchor="rm")
        # large black rubber pad on the lower part, a small screw sticking out below the box
        d.rounded_rectangle([22 * PX, 236 * PX, w - 22 * PX, h - 30 * PX], 10 * PX, fill=(30, 30, 32))
        d.rounded_rectangle([30 * PX, 244 * PX, w - 30 * PX, h - 40 * PX], 8 * PX, fill=(42, 42, 45))
        d.rectangle([w / 2 - 9 * PX, h - 4 * PX, w / 2 + 9 * PX, h + 10 * PX], fill=(36, 36, 38))
        # name moulded into the rubber: dark frame and letters "POSS" (our own name, not the product's logo)
        lx0, ly0, lx1, ly1 = 52 * PX, 256 * PX, w - 52 * PX, 292 * PX
        d.rounded_rectangle([lx0, ly0, lx1, ly1], 6 * PX, outline=(66, 66, 70), width=3 * PX)
        d.text(((lx0 + lx1) / 2, (ly0 + ly1) / 2), "POSS", font=pfont("black", 26 * PX), fill=(66, 66, 70), anchor="mm")
    elif kind == "Dist+":    # yellow, small box, two large knobs high, name plate, LED and small silver push button
                             # one below the other in the middle
        w, h = 206 * PX, 356 * PX
        img = Image.new("RGBA", (w + 20 * PX, h + 20 * PX), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        body(d, w, h, (250, 212, 24), radius=8)
        pedal_knob(d, 62 * PX, 58 * PX, 34 * PX)
        pedal_knob(d, w - 62 * PX, 58 * PX, 34 * PX)
        f = pfont("helv", 12 * PX)
        d.text((62 * PX, 100 * PX), "OUTPUT", font=f, fill=(20, 20, 20), anchor="mt")
        d.text((w - 62 * PX, 100 * PX), "DISTORTION", font=f, fill=(20, 20, 20), anchor="mt")
        # name plate: black rounded frame and black letters "NXR" (our own name, not the product's logo)
        px0, py0, px1, py1 = 58 * PX, 140 * PX, w - 58 * PX, 182 * PX
        d.rounded_rectangle([px0, py0, px1, py1], 8 * PX, outline=(20, 20, 20), width=3 * PX)
        d.text(((px0 + px1) / 2, (py0 + py1) / 2), "NXR", font=pfont("helvb", 30 * PX), fill=(20, 20, 20), anchor="mm")
        pedal_led(d, w / 2, 214 * PX, r=6 * PX)          # LED in the middle, above the footswitch
        small_stomp(d, w / 2, 262 * PX, 15 * PX)
        d.text((w / 2, 314 * PX), "Distortion ++", font=pfont("helv", 26 * PX), fill=(20, 20, 20), anchor="mm")
    elif kind == "Eb":       # EP boost: narrow mini box, black face in a silver bevelled frame, clear
                             # ribbed knob high up, LED below it, script name, small footswitch at the bottom
        w, h = 142 * PX, 360 * PX
        img = Image.new("RGBA", (w + 20 * PX, h + 20 * PX), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        body(d, w, h, (176, 176, 180), radius=8)                        # silver bevel
        d.rounded_rectangle([9 * PX, 9 * PX, w - 9 * PX, h - 12 * PX], 5 * PX, fill=(26, 26, 28))
        # power jack mark at the top: + - (o) -
        f = pfont("helv", 10 * PX)
        cy = 24 * PX
        d.text((w / 2 - 30 * PX, cy), "+", font=f, fill=(200, 200, 204), anchor="mm")
        d.line([(w / 2 - 24 * PX, cy), (w / 2 - 8 * PX, cy)], fill=(200, 200, 204), width=PX)
        d.ellipse([w / 2 - 7 * PX, cy - 6 * PX, w / 2 + 7 * PX, cy + 6 * PX], outline=(200, 200, 204), width=PX)
        d.ellipse([w / 2 - 2 * PX, cy - 2 * PX, w / 2 + 2 * PX, cy + 2 * PX], fill=(200, 200, 204))
        d.line([(w / 2 + 8 * PX, cy), (w / 2 + 24 * PX, cy)], fill=(200, 200, 204), width=PX)
        d.text((w / 2 + 30 * PX, cy - PX), "-", font=f, fill=(200, 200, 204), anchor="mm")
        # clear knob with white ribs and a white line
        kx, ky, r = w / 2, 84 * PX, 33 * PX
        d.ellipse([kx - r - 2 * PX, ky - r + 2 * PX, kx + r + 4 * PX, ky + r + 6 * PX], fill=(0, 0, 0, 150))
        d.ellipse([kx - r, ky - r, kx + r, ky + r], fill=(84, 88, 94), outline=(230, 232, 236), width=2 * PX)
        d.ellipse([kx - r * 0.78, ky - r * 0.78, kx + r * 0.78, ky + r * 0.78], fill=(58, 60, 66))
        for k in range(-3, 4):
            x = kx + k * r * 0.2
            half = (r * r - (x - kx) ** 2) ** 0.5 * 0.82
            d.line([(x, ky - half), (x, ky + half)], fill=(236, 238, 242), width=2 * PX)
        d.line([(kx, ky + 4 * PX), (kx - 6 * PX, ky + r * 0.75)], fill=(250, 250, 252), width=3 * PX)
        pedal_led(d, w / 2, 138 * PX, r=4 * PX)
        # script name in silver: "Eb" and "-booster" (our own name, not the product's logo)
        silver = (196, 198, 204)
        d.text((w / 2, 186 * PX), "Eb", font=pfont("brush", 58 * PX), fill=silver, anchor="mm")
        d.text((w / 2 + 2 * PX, 228 * PX), "-booster", font=pfont("brush", 30 * PX), fill=silver, anchor="mm")
        f = pfont("helv", 9 * PX)
        d.text((w - 20 * PX, 172 * PX), "IN", font=f, fill=silver, anchor="mm")
        d.text((22 * PX, 236 * PX), "OUT", font=f, fill=silver, anchor="mm")
        stomp(d, w / 2, 314 * PX, 16 * PX)
    else:                    # RAT: black, almost square, three knobs in a row a third of the way down,
                             # LED in the middle, small silver push button low in the middle
        w, h = 290 * PX, 356 * PX
        img = Image.new("RGBA", (w + 20 * PX, h + 20 * PX), (0, 0, 0, 0))
        d = ImageDraw.Draw(img)
        body(d, w, h, (44, 44, 46), radius=6)
        d.rectangle([4 * PX, h - 16 * PX, w - 4 * PX, h - 6 * PX], fill=(24, 24, 26))   # base plate lip
        f = pfont("narrowb", 14 * PX)                     # labels in white boxes along the top
        for x, name in ((60, "DISTORTION"), (145, "FILTER"), (230, "VOLUME")):
            d.rectangle([(x - 42) * PX, 22 * PX, (x + 42) * PX, 46 * PX], outline=(230, 230, 230), width=2 * PX)
            d.text((x * PX, 34 * PX), name, font=f, fill=(236, 236, 236), anchor="mm")
        for x in (60, 145, 230):                                                          # large knurled knobs
            pedal_knob(d, x * PX, 104 * PX, 33 * PX, cap=(22, 22, 24))
        # name plate: white frame and white letters "MOUSE" (our own name, not the product's logo);
        # the red LED is a small triangle inside the O, as the original puts it inside a letter
        px0, py0, px1, py1 = 50 * PX, 150 * PX, w - 50 * PX, 198 * PX
        d.rectangle([px0, py0, px1, py1], fill=(30, 30, 32), outline=(236, 236, 236), width=3 * PX)
        f = pfont("black", 36 * PX)
        tw = d.textlength("MOUSE", font=f)
        tx, ty = (px0 + px1 - tw) / 2, (py0 + py1) / 2
        d.text((tx, ty), "MOUSE", font=f, fill=(236, 236, 236), anchor="lm")
        ox = tx + d.textlength("M", font=f) + d.textlength("O", font=f) / 2
        d.polygon([(ox, ty - 7 * PX), (ox - 6 * PX, ty + 5 * PX), (ox + 6 * PX, ty + 5 * PX)], fill=(255, 52, 40))
        small_stomp(d, w / 2, 280 * PX, 15 * PX)
    shadow = Image.new("RGBA", img.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle([6 * PX, 10 * PX, w + 6 * PX, h + 10 * PX], 12 * PX, fill=(0, 0, 0, 120))
    shadow = shadow.filter(ImageFilter.GaussianBlur(6 * PX))
    shadow.alpha_composite(img)
    # a margin on both sides, so the jacks are not cut off at the edge of the picture
    m = 12 * PX
    out = Image.new("RGBA", (shadow.width + 2 * m, shadow.height), (0, 0, 0, 0))
    if kind == "Eb":    # IN on the right, higher; OUT on the left, lower (as in product photos)
        side_jacks(ImageDraw.Draw(out), m, m + w, 0, ys=(236 * PX, 172 * PX))
    elif kind != "RAT":   # the RAT's jacks do not stick out past the box seen from above
        side_jacks(ImageDraw.Draw(out), m, m + w, {"TS9": 180, "DS-1": 160, "Dist+": 160}.get(kind, 130) * PX)
    out.alpha_composite(shadow, (m, 0))
    shadow = out
    return shadow.resize((shadow.width // PX, shadow.height // PX), Image.LANCZOS)


def boost_pages():
    """boost.png: five 1280 x 628 pictures, one under the other, one per Boost Type."""
    strip = Image.new("RGB", (W, H * len(BOOST_TYPES)))
    pages = []
    label = font(19)
    for i, kind in enumerate(BOOST_TYPES):
        page = gold_page(None, BOOST_SECTIONS, BOOST_KNOBS)
        p = pedal(kind)
        page.alpha_composite(p, (int(PEDAL_CENTRE[0] - p.width / 2), int(PEDAL_CENTRE[1] - p.height / 2)))
        d = ImageDraw.Draw(page)
        centred_text(d, SEL_POS[0] + SEL_W / 2, SEL_POS[1] - 30, "BOOSTER", label, INK)
        strip.paste(page.convert("RGB"), (0, i * H))
        pages.append(page)
    strip.save(os.path.join(OUT, "boost.png"), optimize=True)
    return pages


def type_selector():
    """boosttype.png: the Boost Type lever, one frame per type, five buttons each; the chosen one is lit."""
    fh = SEL_BTN * len(BOOST_TYPES)
    strip = Image.new("RGBA", (SEL_W, fh * len(BOOST_TYPES)), (0, 0, 0, 0))
    f = font(24)
    frames = []
    for sel in range(len(BOOST_TYPES)):
        fr = Image.new("RGBA", (SEL_W, fh), (0, 0, 0, 0))
        d = ImageDraw.Draw(fr)
        for k, name in enumerate(BOOST_TYPES):
            y0, y1 = k * SEL_BTN + 5, (k + 1) * SEL_BTN - 5
            lit = k == sel
            d.rounded_rectangle([2, y0, SEL_W - 3, y1], 10, fill=(8, 8, 8, 255))
            d.rounded_rectangle([6, y0 + 4, SEL_W - 7, y1 - 4], 8, fill=LIT_FACE if lit else (34, 34, 36, 255))
            cy = (y0 + y1) / 2
            d.ellipse([22, cy - 7, 36, cy + 7], fill=(255, 60, 44, 255) if lit else (70, 24, 20, 255))
            name = {"DS-1": "D3-1", "RAT": "MOUSE"}.get(name, name)   # the buttons show our own names
            tw = d.textlength(name, font=f)
            d.text(((SEL_W + 30) / 2 - tw / 2, cy - 15), name, font=f, fill=LIT if lit else (210, 200, 176, 255))
        strip.paste(fr, (0, sel * fh))
        frames.append(fr)
    strip.save(os.path.join(OUT, "boosttype.png"), optimize=True)
    return frames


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
    """Marshall JCM800 style knob at s x s: (turning part, light that does not turn, shadow).
    Black fluted skirt, bright brushed gold top cap with a chamfered edge, black pointer line."""
    c = s / 2.0
    r_skirt, r_cap = s * 0.38, s * 0.275
    turn = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    d = ImageDraw.Draw(turn)
    d.ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=(16, 16, 17, 255))
    n = 36
    for k in range(n):                                     # flutes: alternating dark grooves and slightly lit ribs
        a = 2 * math.pi * k / n
        for off, col, wdt in ((0.0, (8, 8, 9, 255), max(3, s // 80)), (0.5, (58, 58, 62, 255), max(2, s // 120))):
            aa = a + 2 * math.pi * off / n
            x0, y0 = c + math.sin(aa) * r_skirt * 0.80, c - math.cos(aa) * r_skirt * 0.80
            x1, y1 = c + math.sin(aa) * (r_skirt - 1), c - math.cos(aa) * (r_skirt - 1)
            d.line([(x0, y0), (x1, y1)], fill=col, width=wdt)
    # skirt top face slightly lighter than the fluted edge
    d.ellipse([c - r_skirt * 0.84, c - r_skirt * 0.84, c + r_skirt * 0.84, c + r_skirt * 0.84], fill=(30, 30, 32, 255))
    # cap shadow on the skirt, then chamfer, then brushed gold top
    d.ellipse([c - r_cap * 1.08 + 2, c - r_cap * 1.08 + 3, c + r_cap * 1.08 + 2, c + r_cap * 1.08 + 3], fill=(6, 6, 7, 255))
    d.ellipse([c - r_cap * 1.07, c - r_cap * 1.07, c + r_cap * 1.07, c + r_cap * 1.07], fill=(120, 96, 44, 255))
    d.ellipse([c - r_cap * 1.07, c - r_cap * 1.07, c + r_cap * 1.07, c + r_cap * 1.07], outline=(236, 214, 150, 255), width=max(2, s // 120))
    cap = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    cd = ImageDraw.Draw(cap)
    for k in range(48):                                    # radial brushed brass
        r = r_cap * (1 - k / 48.0)
        v = 0.86 + (0.05 if k % 2 else 0.0) + 0.12 * k / 48.0
        cd.ellipse([c - r, c - r, c + r, c + r], fill=(int(min(255, 232 * v)), int(min(255, 196 * v)), int(min(255, 112 * v)), 255))
    # metallic sheen: brighter band across the upper left, soft shade at the lower right
    sheen = Image.new("L", (s, s), 0)
    ImageDraw.Draw(sheen).ellipse([c - r_cap * 0.9, c - r_cap * 1.0, c + r_cap * 0.2, c + r_cap * 0.1], fill=90)
    sheen = sheen.filter(ImageFilter.GaussianBlur(s / 18))
    cm = Image.new("L", (s, s), 0)
    ImageDraw.Draw(cm).ellipse([c - r_cap, c - r_cap, c + r_cap, c + r_cap], fill=255)
    cap.paste((255, 246, 210, 255), mask=ImageChops.multiply(sheen, cm))
    shade = Image.new("L", (s, s), 0)
    ImageDraw.Draw(shade).ellipse([c + r_cap * 0.1, c + r_cap * 0.2, c + r_cap * 1.1, c + r_cap * 1.1], fill=70)
    shade = shade.filter(ImageFilter.GaussianBlur(s / 16))
    cap.paste((120, 92, 36, 255), mask=ImageChops.multiply(shade, cm))
    turn.alpha_composite(cap)
    d = ImageDraw.Draw(turn)
    d.ellipse([c - r_cap, c - r_cap, c + r_cap, c + r_cap], outline=(150, 120, 56, 255), width=max(1, s // 200))
    # black pointer from the edge of the skirt across the chamfer onto the cap
    pw = max(5, s // 26)
    d.line([(c, c - r_skirt * 0.98), (c, c - r_cap * 0.30)], fill=(8, 8, 9, 255), width=pw)
    turn_mask = turn
    light = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    lg = Image.new("L", (s, s), 0)
    ImageDraw.Draw(lg).ellipse([c - r_skirt, c - r_skirt * 1.3, c + r_skirt * 0.4, c + r_skirt * 0.2], fill=60)
    lg = lg.filter(ImageFilter.GaussianBlur(s / 14))
    m = Image.new("L", (s, s), 0)
    ImageDraw.Draw(m).ellipse([c - r_skirt, c - r_skirt, c + r_skirt, c + r_skirt], fill=255)
    light.paste((255, 255, 255, 255), mask=ImageChops.multiply(lg, m))
    # subtle specular on the skirt rim
    ImageDraw.Draw(light).arc([c - r_skirt + 2, c - r_skirt + 2, c + r_skirt - 2, c + r_skirt - 2], 195, 290, fill=(150, 150, 156, 150), width=max(2, s // 90))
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
    boost_imgs, sel_frames = boost_pages(), type_selector()
    fx_img = fx_page()
    KNOB_NOON = knob()
    preview(amp, [(x, KNOB_Y) for _n, x in AMP_KNOBS], AMP_SWITCHES, "ui-preview-amp.png")
    for i, (page, sel) in enumerate(zip(boost_imgs, sel_frames)):
        page = page.copy()
        page.alpha_composite(sel, SEL_POS)
        preview(page, [(x, y) for _n, x, y in BOOST_KNOBS], BOOST_SWITCHES, "ui-preview-boost-%d.png" % i)
    rear_prev = rear.copy()
    rear_prev.alpha_composite(step_idle, STEP_POS)
    preview(rear_prev, [(x, y) for _n, x, y in BACK_KNOBS], BACK_SWITCHES, "ui-preview-cab.png")
    preview(fx_img, [(x, y) for _n, x, y in FX_KNOBS], FX_SWITCHES, "ui-preview-fx.png")
    print("wrote", os.path.normpath(OUT))
