"""Page EQ (2026-12-22): the graphic EQ after the cabinet, as on Neural Capture's CAB EQ page.

Writes assets/eq.png and assets/back.png (back.png lost its HIGH CUT and LOW CUT scales: High Cut moved to page EQ, the input Low Cut was retired).
The faders and their names come from the UI kit; this picture gives the page its gold panel and
the lever its name and OFF / ON marks. The lever itself is assets/lever2.png (from Neural Capture).
"""
import os
from PIL import ImageDraw
import make_art as m

LEVER_W, LEVER_H = 64, 130
EQ_LEVER = ("EQ", 120, 250)   # as in ui.json: x, y of the lever

if __name__ == "__main__":
    m.back()
    img = m.gold_page("", [], [])
    d = ImageDraw.Draw(img)
    name, x, y = EQ_LEVER
    cx, cy = x + LEVER_W / 2, y + LEVER_H / 2
    m.centred_text(d, cx, y - 34, name, m.font(22), m.INK)
    f = m.font(20)
    d.text((cx + 38, cy - 50), "OFF", font=f, fill=m.INK)
    d.text((cx + 38, cy + 28), "ON", font=f, fill=m.INK)
    m.centred_text(d, cx + 20, 470, "GRAPHIC EQ", m.font(18), m.INK)
    m.centred_text(d, cx + 20, 494, "after the cabinet", m.font(18), m.INK)
    img.convert("RGB").save(os.path.join(m.OUT, "eq.png"), optimize=True)
    print("wrote assets/eq.png and assets/back.png")
