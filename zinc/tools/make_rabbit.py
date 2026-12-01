#!/usr/bin/env python3
"""Draw the zombie rabbit sheet: zinc/assets/zombie-rabbit.bmp.

Two 32x28 frames, facing right, feet on the bottom row:
  0  sitting
  1  leaping
Colours and outline match the zombie coyote.
"""

from pathlib import Path
from PIL import Image, ImageDraw

from make_coyote import COLOURS, I, NAMES

OUT = Path(__file__).resolve().parents[1] / "assets" / "zombie-rabbit.bmp"
W, H = 32, 28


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
                if 0 <= nx < W and 0 <= ny < H and source[nx, ny] not in (
                        I["key"], I["blood"]):
                    target[x, y] = I["line"]
                    break
    return result


def sitting(d):
    # Far ear flops, near ear stands.
    d.polygon([(19, 11), (13, 5), (11, 6), (16, 13)], fill=I["far"])
    d.ellipse((2, 17, 7, 22), fill=I["pale"])                       # tail
    d.polygon([(5, 20), (8, 15), (14, 13), (20, 15), (22, 21), (18, 25),
               (8, 25)], fill=I["light"])
    d.ellipse((5, 16, 15, 25), fill=I["light"])                     # haunch
    d.arc((5, 16, 15, 25), 250, 70, fill=I["coat"])
    d.polygon([(8, 15), (14, 13), (19, 15), (13, 17)], fill=I["coat"])
    d.polygon([(17, 20), (22, 18), (21, 23), (17, 24)], fill=I["pale"])
    d.rectangle((8, 25, 16, 26), fill=I["coat"])                    # hind foot
    d.line([(19, 22), (20, 26)], fill=I["light"], width=2)          # fore leg
    d.rectangle((20, 25, 23, 26), fill=I["light"])
    d.ellipse((17, 9, 28, 18), fill=I["light"])                     # head
    d.polygon([(25, 13), (29, 14), (28, 17), (24, 17)], fill=I["pale"])
    d.polygon([(20, 11), (21, 1), (23, 1), (24, 10)], fill=I["light"])
    d.line([(22, 3), (22, 8)], fill=I["skin"])
    d.polygon([(10, 18), (15, 18), (14, 22), (11, 21)], fill=I["wound"])
    d.line([(12, 18), (11, 21)], fill=I["bone"])
    d.line([(14, 18), (13, 21)], fill=I["bone"])
    d.rectangle((24, 12, 25, 13), fill=I["eye"])
    d.line([(23, 11), (26, 12)], fill=I["line"])
    d.point((29, 14), fill=I["nose"])
    d.rectangle((26, 17, 26, 19), fill=I["bone"])                   # tooth
    d.point([(24, 18), (24, 19)], fill=I["blood"])
    d.point([(18, 15), (7, 21), (8, 20)], fill=I["sick"])


def leaping(d):
    # Ears swept back, hind legs trailing.
    d.polygon([(21, 9), (12, 3), (10, 5), (19, 12)], fill=I["far"])
    d.line([(11, 18), (5, 21), (1, 25)], fill=I["far"], width=2)
    d.line([(22, 17), (27, 21)], fill=I["far"], width=2)
    d.ellipse((4, 10, 9, 15), fill=I["pale"])
    d.polygon([(7, 14), (12, 10), (20, 10), (25, 13), (23, 18), (15, 19),
               (8, 18)], fill=I["light"])
    d.ellipse((7, 11, 16, 19), fill=I["light"])
    d.arc((7, 11, 16, 19), 250, 70, fill=I["coat"])
    d.polygon([(9, 12), (20, 10), (22, 12), (13, 13)], fill=I["coat"])
    d.polygon([(17, 17), (23, 16), (22, 18), (17, 19)], fill=I["pale"])
    d.line([(10, 18), (6, 23), (2, 26)], fill=I["light"], width=3)
    d.rectangle((1, 25, 4, 26), fill=I["coat"])
    d.line([(21, 17), (26, 23)], fill=I["light"], width=2)
    d.rectangle((26, 23, 28, 24), fill=I["light"])
    d.ellipse((20, 7, 30, 16), fill=I["light"])
    d.polygon([(27, 11), (31, 12), (30, 15), (26, 15)], fill=I["pale"])
    d.polygon([(22, 9), (14, 1), (12, 2), (20, 11)], fill=I["light"])
    d.line([(15, 3), (19, 7)], fill=I["skin"])
    d.polygon([(12, 13), (17, 13), (16, 16), (13, 16)], fill=I["wound"])
    d.line([(14, 13), (13, 16)], fill=I["bone"])
    d.line([(16, 13), (15, 16)], fill=I["bone"])
    d.rectangle((26, 10, 27, 11), fill=I["eye"])
    d.line([(25, 9), (28, 10)], fill=I["line"])
    d.point((31, 12), fill=I["nose"])
    d.rectangle((28, 15, 28, 17), fill=I["bone"])
    d.point([(26, 17), (26, 18)], fill=I["blood"])


def main():
    sheet = Image.new("P", (W * 2, H), I["key"])
    palette = [channel for name in NAMES for channel in COLOURS[name]]
    sheet.putpalette(palette + [0] * (768 - len(palette)))
    for index, draw in enumerate((sitting, leaping)):
        image = Image.new("P", (W, H), I["key"])
        draw(ImageDraw.Draw(image))
        sheet.paste(outline(image), (index * W, 0))
    sheet.save(OUT, format="BMP")
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
