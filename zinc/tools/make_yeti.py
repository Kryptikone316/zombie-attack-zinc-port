#!/usr/bin/env python3
"""Draw the rescuing yeti: zinc/assets/yeti-ally.bmp.

Three 88x76 frames, facing right, feet on the bottom row:
  0  standing, arms ready
  1  fallen on his back
  2  pouncing
Thick pale fur and very large feet. The small distant yeti of the commando's
gag is separate art (yeti.bmp) and is left alone.
"""

from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[1] / "assets" / "yeti-ally.bmp"
W, H = 88, 76

COLOURS = {
    "key": (255, 0, 255),
    "line": (34, 32, 48),
    "deep": (104, 116, 150),
    "shade": (146, 162, 192),
    "fur": (196, 208, 226),
    "white": (234, 240, 248),
    "skin": (92, 100, 132),
    "palm": (70, 74, 100),
    "eye": (255, 200, 52),
    "tooth": (236, 228, 204),
    "mouth": (96, 36, 48),
    "claw": (52, 48, 62),
}
NAMES = list(COLOURS)
I = {name: index for index, name in enumerate(NAMES)}


def tufts(d, points, colour, step=5, size=3):
    """A ragged fur edge: small spikes pointing away from the shape's centre."""
    cx = sum(x for x, y in points) / len(points)
    cy = sum(y for x, y in points) / len(points)
    for (x0, y0), (x1, y1) in zip(points, points[1:] + points[:1]):
        length = max(abs(x1 - x0), abs(y1 - y0))
        for n in range(0, length, step):
            t = n / length
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            ox, oy = x - cx, y - cy
            norm = max((ox * ox + oy * oy) ** 0.5, 1)
            tip = (x + ox / norm * size, y + oy / norm * size + 1)
            d.polygon([(x - 2, y), (x + 2, y), tip], fill=I[colour])


def mass(d, points, colour="fur", size=3):
    d.polygon(points, fill=I[colour])
    tufts(d, points, colour, size=size)


def strands(d, spots, colour, drop=3):
    for x, y in spots:
        d.line([(x, y), (x - 1, y + drop)], fill=I[colour])


def hand(d, x, y):
    d.ellipse((x - 6, y - 4, x + 6, y + 5), fill=I["skin"])
    d.ellipse((x - 3, y - 1, x + 3, y + 3), fill=I["palm"])
    for dx in (-4, 0, 4):
        d.line([(x + dx, y + 4), (x + dx + 1, y + 7)], fill=I["claw"], width=2)


def foot(d, x, y):
    """Famously large."""
    d.ellipse((x - 4, y - 8, x + 22, y + 1), fill=I["skin"])
    d.rectangle((x - 2, y - 3, x + 19, y), fill=I["skin"])
    for dx in (9, 14, 19):
        d.line([(x + dx, y - 5), (x + dx + 3, y - 1)], fill=I["palm"])
        d.point((x + dx + 4, y), fill=I["claw"])


def face(d, x, y):
    """Head centred near (x, y), looking right."""
    mass(d, [(x - 15, y - 4), (x - 9, y - 13), (x + 2, y - 15),
             (x + 11, y - 9), (x + 12, y + 6), (x + 2, y + 13),
             (x - 12, y + 9)], "white", 3)
    d.polygon([(x - 1, y - 5), (x + 9, y - 5), (x + 13, y + 1),
               (x + 12, y + 7), (x + 3, y + 9), (x - 3, y + 2)], fill=I["skin"])
    d.line([(x - 2, y - 5), (x + 10, y - 6)], fill=I["white"], width=2)
    d.rectangle((x + 2, y - 3, x + 3, y - 2), fill=I["eye"])
    d.rectangle((x + 8, y - 3, x + 9, y - 2), fill=I["eye"])
    d.line([(x + 1, y - 4), (x + 4, y - 4)], fill=I["line"])
    d.line([(x + 7, y - 4), (x + 10, y - 4)], fill=I["line"])
    d.rectangle((x + 9, y, x + 12, y + 1), fill=I["line"])
    d.polygon([(x + 2, y + 4), (x + 11, y + 4), (x + 9, y + 8),
               (x + 3, y + 8)], fill=I["mouth"])
    for tx in (x + 3, x + 9):
        d.polygon([(tx, y + 8), (tx + 2, y + 8), (tx + 1, y + 4)],
                  fill=I["tooth"])
    mass(d, [(x - 9, y + 8), (x + 3, y + 11), (x - 2, y + 17),
             (x - 10, y + 15)], "white", 2)


def standing(d):
    # Far arm and leg, in shadow.
    mass(d, [(48, 27), (61, 33), (69, 48), (65, 53), (55, 44), (46, 38)], "deep")
    hand(d, 68, 54)
    mass(d, [(40, 48), (51, 49), (55, 63), (53, 70), (42, 69), (39, 58)], "deep")
    foot(d, 44, 74)
    # Huge hunched back and chest.
    mass(d, [(11, 34), (17, 20), (29, 12), (43, 14), (54, 24), (56, 39),
             (49, 52), (35, 57), (20, 54), (12, 46)])
    d.polygon([(13, 36), (19, 24), (27, 18), (25, 34), (20, 48), (14, 45)],
              fill=I["shade"])
    d.polygon([(30, 14), (42, 16), (49, 23), (38, 21), (28, 20)], fill=I["white"])
    mass(d, [(37, 34), (50, 31), (52, 46), (42, 54), (34, 46)], "white", 2)
    strands(d, [(22, 28), (27, 35), (19, 40), (31, 45), (24, 48), (33, 25),
                (45, 40), (40, 48)], "deep", 4)
    # Near leg.
    mass(d, [(19, 49), (33, 50), (36, 62), (31, 71), (20, 70), (16, 60)])
    strands(d, [(23, 57), (28, 63), (24, 66)], "shade")
    foot(d, 20, 74)
    face(d, 53, 23)
    # Near arm, long enough to reach the knee.
    mass(d, [(25, 24), (37, 25), (42, 39), (46, 52), (43, 58), (33, 56),
             (29, 44), (22, 34)])
    d.polygon([(25, 26), (32, 27), (36, 40), (31, 42), (24, 33)], fill=I["white"])
    strands(d, [(31, 38), (37, 46), (40, 51), (34, 50)], "shade", 4)
    hand(d, 40, 60)


def fallen(d):
    # On his back, head to the left, one arm flung up.
    foot(d, 62, 66)
    mass(d, [(52, 60), (66, 58), (72, 67), (58, 72)], "deep")
    mass(d, [(16, 60), (28, 50), (46, 49), (60, 58), (58, 70), (38, 73),
             (20, 71)])
    d.polygon([(20, 67), (40, 68), (56, 66), (50, 71), (28, 71)], fill=I["shade"])
    mass(d, [(30, 53), (46, 53), (50, 62), (34, 63)], "white", 2)
    mass(d, [(26, 55), (22, 40), (25, 33), (33, 36), (34, 52)])
    hand(d, 28, 31)
    mass(d, [(50, 61), (68, 63), (71, 71), (52, 72)])
    foot(d, 66, 74)
    mass(d, [(5, 58), (12, 50), (23, 52), (25, 66), (15, 73), (5, 69)], "white")
    d.polygon([(8, 56), (17, 55), (20, 62), (14, 66), (7, 63)], fill=I["skin"])
    for ex in (10, 15):
        d.line([(ex, 58), (ex + 2, 60)], fill=I["line"])
        d.line([(ex, 60), (ex + 2, 58)], fill=I["line"])
    d.line([(10, 63), (16, 63)], fill=I["mouth"], width=2)
    mass(d, [(34, 66), (48, 64), (56, 70), (40, 73)], "shade", 2)
    strands(d, [(24, 58), (30, 62), (44, 57), (52, 66)], "deep")


def pouncing(d):
    # Stretched out flat in the air, both arms reaching.
    mass(d, [(40, 22), (62, 18), (74, 26), (71, 32), (56, 29), (42, 33)], "deep")
    hand(d, 77, 31)
    mass(d, [(14, 36), (26, 40), (20, 55), (10, 58), (6, 52)], "deep")
    foot(d, 1, 62)
    mass(d, [(13, 38), (20, 23), (35, 16), (52, 20), (59, 31), (50, 43),
             (33, 49), (18, 48)])
    d.polygon([(17, 37), (25, 25), (37, 19), (34, 31), (24, 44), (19, 45)],
              fill=I["shade"])
    mass(d, [(38, 33), (54, 31), (47, 43), (35, 46)], "white", 2)
    strands(d, [(25, 30), (30, 38), (22, 42), (40, 24), (45, 38)], "deep", 4)
    mass(d, [(22, 45), (35, 47), (31, 58), (20, 67), (13, 62), (19, 54)])
    foot(d, 10, 72)
    face(d, 62, 27)
    mass(d, [(39, 31), (52, 37), (66, 47), (76, 51), (73, 60), (59, 56),
             (45, 47), (36, 39)])
    d.polygon([(41, 33), (51, 39), (63, 48), (55, 49), (43, 41)], fill=I["white"])
    strands(d, [(50, 45), (60, 51), (67, 55)], "shade", 4)
    hand(d, 77, 59)


def outline(image):
    source = image.load()
    result = image.copy()
    target = result.load()
    for y in range(H):
        for x in range(W):
            if source[x, y] != I["key"]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < W and 0 <= ny < H and source[nx, ny] != I["key"]:
                    target[x, y] = I["line"]
                    break
    return result


def main():
    sheet = Image.new("P", (W * 3, H), I["key"])
    palette = [channel for name in NAMES for channel in COLOURS[name]]
    sheet.putpalette(palette + [0] * (768 - len(palette)))
    for index, draw in enumerate((standing, fallen, pouncing)):
        image = Image.new("P", (W, H), I["key"])
        draw(ImageDraw.Draw(image))
        sheet.paste(outline(image), (index * W, 0))
    sheet.save(OUT, format="BMP")
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
