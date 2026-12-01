#!/usr/bin/env python3
"""Draw the zombie coyote sheet: zinc/assets/zombie-coyote.bmp.

Three 64x40 frames, facing right, feet on the bottom row:
  0 and 1  running
  2        head down, feeding
The dead pose is made from frame 0 by make_corpses.py. To use painted art
instead, keep this layout, the magenta key, and the uncompressed 8-bit format.
"""

from pathlib import Path
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[1] / "assets" / "zombie-coyote.bmp"
W, H = 64, 40

COLOURS = {
    "key": (255, 0, 255),
    "line": (34, 30, 44),
    "far": (72, 62, 60),
    "saddle": (80, 68, 64),
    "coat": (128, 110, 94),
    "light": (166, 148, 124),
    "pale": (196, 182, 156),
    "sick": (116, 120, 94),
    "skin": (150, 102, 100),
    "wound": (112, 32, 38),
    "blood": (158, 36, 36),
    "bone": (206, 194, 166),
    "eye": (232, 52, 30),
    "nose": (22, 18, 26),
}
NAMES = list(COLOURS)
I = {name: index for index, name in enumerate(NAMES)}


def limb(d, points, colour, thick=3, thin=2):
    """An upper segment, a slimmer lower one, and a paw."""
    d.line(points[:2], fill=I[colour], width=thick)
    d.line(points[1:], fill=I[colour], width=thin, joint="curve")
    x, y = points[-1]
    d.rectangle((x - 1, y - 1, x + 2, y), fill=I[colour])


def tail(d, lift):
    d.polygon([(18, 17), (11, 18 - lift), (5, 23 - lift), (1, 30 - lift),
               (4, 33 - lift), (9, 29 - lift), (13, 24), (19, 23)], fill=I["coat"])
    d.line([(16, 18), (10, 19 - lift), (5, 24 - lift)], fill=I["saddle"], width=2)
    d.polygon([(1, 30 - lift), (4, 33 - lift), (7, 30 - lift), (4, 27 - lift)],
              fill=I["saddle"])
    d.line([(8, 28 - lift), (12, 24)], fill=I["light"])


def torso(d):
    d.polygon([(14, 19), (19, 15), (27, 16), (35, 14), (43, 14), (47, 18),
               (45, 24), (40, 26), (33, 23), (25, 23), (21, 26), (15, 25)],
              fill=I["coat"])
    # Dark saddle along the spine, paler belly and chest.
    d.polygon([(17, 17), (27, 16), (35, 14), (43, 15), (38, 18), (28, 19),
               (20, 19)], fill=I["saddle"])
    d.polygon([(25, 23), (33, 21), (40, 24), (33, 23)], fill=I["light"])
    d.polygon([(42, 20), (46, 19), (44, 25), (40, 25)], fill=I["pale"])
    # Haunch.
    d.ellipse((15, 18, 25, 28), fill=I["coat"])
    d.arc((16, 19, 25, 28), 40, 150, fill=I["saddle"])
    # Mange and a torn flank showing ribs.
    d.polygon([(17, 20), (21, 19), (22, 22), (18, 23)], fill=I["sick"])
    d.point([(19, 21), (20, 21)], fill=I["skin"])
    d.polygon([(28, 18), (37, 18), (36, 22), (30, 22)], fill=I["wound"])
    for x in (30, 33, 36):
        d.line([(x, 18), (x - 1, 21)], fill=I["bone"])
    d.point([(31, 22), (35, 23)], fill=I["blood"])
    for x, y in ((24, 17), (40, 17), (22, 22), (39, 21), (26, 21)):
        d.point((x, y), fill=I["light"])
    for x, y in ((19, 16), (23, 15), (31, 15), (38, 14), (45, 22)):
        d.point((x, y), fill=I["saddle"])


def head_up(d, jaw):
    d.polygon([(37, 16), (44, 9), (51, 9), (49, 18), (45, 23), (40, 20)],
              fill=I["coat"])
    d.polygon([(39, 15), (45, 9), (47, 11), (41, 17)], fill=I["saddle"])
    d.polygon([(46, 16), (49, 13), (48, 19), (45, 22)], fill=I["pale"])
    # Far ear, skull, long narrow muzzle, near ear.
    d.polygon([(50, 8), (54, 1), (55, 9)], fill=I["far"])
    d.polygon([(44, 9), (48, 6), (54, 7), (56, 11), (63, 13), (62, 15),
               (55, 15), (50, 16), (45, 13)], fill=I["coat"])
    d.polygon([(53, 13), (62, 14), (55, 15), (50, 16)], fill=I["pale"])
    d.line([(48, 7), (53, 8)], fill=I["light"])
    d.polygon([(44, 9), (44, 0), (50, 7)], fill=I["coat"])
    d.polygon([(45, 7), (45, 3), (48, 7)], fill=I["skin"])
    d.line([(44, 0), (44, 3)], fill=I["saddle"])
    d.rectangle((52, 9, 53, 10), fill=I["eye"])
    d.line([(51, 8), (54, 9)], fill=I["line"])
    d.rectangle((62, 12, 63, 13), fill=I["nose"])
    # Hanging jaw with teeth and a drip.
    d.polygon([(51, 16), (59, 16 + jaw), (57, 18 + jaw), (50, 18)], fill=I["far"])
    d.line([(53, 16), (60, 15)], fill=I["wound"])
    d.point([(55, 16), (58, 16), (56, 17 + jaw)], fill=I["bone"])
    d.point([(57, 19 + jaw), (57, 20 + jaw)], fill=I["blood"])


def head_down(d):
    d.polygon([(39, 15), (46, 17), (53, 26), (48, 31), (42, 24), (39, 20)],
              fill=I["coat"])
    d.polygon([(40, 15), (46, 17), (51, 23), (46, 21)], fill=I["saddle"])
    d.polygon([(42, 22), (48, 30), (45, 26)], fill=I["pale"])
    d.polygon([(51, 25), (55, 18), (56, 27)], fill=I["far"])
    d.polygon([(47, 27), (52, 24), (57, 28), (60, 35), (58, 37), (53, 33),
               (48, 32)], fill=I["coat"])
    d.polygon([(51, 31), (58, 37), (53, 34)], fill=I["pale"])
    d.polygon([(47, 27), (45, 18), (52, 25)], fill=I["coat"])
    d.polygon([(47, 25), (46, 21), (49, 25)], fill=I["skin"])
    d.rectangle((53, 28, 54, 29), fill=I["eye"])
    d.line([(52, 27), (55, 28)], fill=I["line"])
    d.rectangle((59, 35, 60, 36), fill=I["nose"])
    # Muzzle buried in the meal.
    d.polygon([(52, 36), (62, 37), (61, 39), (50, 39)], fill=I["wound"])
    d.point([(54, 36), (57, 37), (61, 36), (51, 38), (63, 39)], fill=I["blood"])
    d.point([(56, 38), (59, 38)], fill=I["bone"])


def outline(image):
    """A one pixel dark edge around the silhouette, as on the other sprites."""
    source = image.load()
    result = image.copy()
    target = result.load()
    for y in range(H):
        for x in range(W):
            if source[x, y] != I["key"]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < W and 0 <= ny < H and source[nx, ny] not in (
                        I["key"], I["blood"]):
                    target[x, y] = I["line"]
                    break
    return result


def frame(index):
    image = Image.new("P", (W, H), I["key"])
    d = ImageDraw.Draw(image)
    if index == 0:          # stretched stride
        limb(d, [(38, 22), (35, 30), (32, 37)], "far")
        limb(d, [(22, 25), (27, 31), (25, 37)], "far")
        tail(d, 0)
        torso(d)
        head_up(d, 2)
        limb(d, [(42, 23), (46, 31), (50, 37)], "coat")
        limb(d, [(19, 25), (13, 30), (15, 34), (11, 38)], "coat")
    elif index == 1:        # gathered stride
        limb(d, [(40, 22), (43, 30), (41, 37)], "far")
        limb(d, [(19, 25), (16, 31), (13, 36)], "far")
        tail(d, 3)
        torso(d)
        head_up(d, 1)
        limb(d, [(42, 23), (39, 30), (36, 38)], "coat")
        limb(d, [(22, 25), (27, 29), (24, 33), (28, 38)], "coat")
    else:                   # feeding
        limb(d, [(39, 22), (38, 30), (39, 37)], "far")
        limb(d, [(22, 25), (25, 31), (23, 37)], "far")
        tail(d, 1)
        torso(d)
        limb(d, [(43, 23), (45, 31), (46, 38)], "coat")
        limb(d, [(19, 25), (15, 31), (18, 34), (17, 38)], "coat")
        head_down(d)
    return outline(image)


def main():
    sheet = Image.new("P", (W * 3, H), I["key"])
    palette = [channel for name in NAMES for channel in COLOURS[name]]
    sheet.putpalette(palette + [0] * (768 - len(palette)))
    for index in range(3):
        sheet.paste(frame(index), (index * W, 0))
    sheet.save(OUT, format="BMP")
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
