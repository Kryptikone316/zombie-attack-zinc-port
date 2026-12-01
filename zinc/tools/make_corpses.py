#!/usr/bin/env python3
"""Build the Enhanced corpse sheet: zinc/assets/corpses.bmp.

One 80x56 cell per enemy type, stacked in type order, each a body lying in a
pool of blood. People are laid on their backs with a lossless quarter turn;
animals are turned belly up. The sheet is ordinary art: any cell can be
repainted by hand, but rerunning this script replaces the whole sheet.

Run after changing any of the source sheets.
"""

from pathlib import Path
from PIL import Image, ImageDraw

ASSETS = Path(__file__).resolve().parents[1] / "assets"
OUT = ASSETS / "corpses.bmp"
CELL_W, CELL_H = 80, 56
KEY = (255, 0, 255)
POOL_DARK = (96, 14, 20)
POOL = (134, 24, 30)
CUT_EDGE = (40, 38, 52)

# Enemy type -> (sheet, crop box or None for the whole sheet, how it falls)
# "neck" is for the long-necked animals, which belly up would rest on their heads
# with the body in the air. It takes (polygon, degrees): the neck and head inside
# the polygon are tipped forward by that much until they lie flat, and only the
# rest of the animal is turned over.
SOURCES = [
    ("zombie", (0, 0, 48, 73), "back"),
    ("zombie", (0, 146, 48, 219), "back"),
    ("zombie", (0, 292, 48, 365), "back"),
    ("animal-chicken", None, "belly"),
    ("animal-pig", None, "belly"),
    ("animal-sheep", None, "belly"),
    ("animal-goat", None, "belly"),
    ("animal-cow", None, "belly"),
    ("animal-llama", None, "neck",
     ([(37, 0), (60, 0), (60, 24), (47, 27), (40, 22), (36, 20)], 55)),
    ("animal-unicorn", None, "neck",
     ([(27, 0), (64, 0), (64, 29), (46, 29), (38, 24), (30, 19), (26, 12)],
      40)),
    ("animal-crow", (0, 0, 32, 32), "belly"),
    ("zombie-coyote", (0, 0, 64, 40), "belly"),
    ("zombie-rabbit", (32, 0, 64, 28), "belly"),
]


def keyed(colour):
    """True for any colour the host's RGB565 treats as see-through."""
    r, g, b = colour
    return r >> 3 == 31 and g >> 2 == 0 and b >> 3 == 31


def drained(image):
    """Key every see-through pixel; drain and darken the rest. Returns a mask."""
    solid = Image.new("1", image.size, 0)
    mask = solid.load()
    pixels = image.load()
    for y in range(image.height):
        for x in range(image.width):
            if keyed(pixels[x, y]):
                pixels[x, y] = KEY
                continue
            mask[x, y] = 1
            r, g, b = pixels[x, y]
            # A little darker than anything still standing.
            grey = (r * 3 + g * 5 + b * 2) // 10
            pixels[x, y] = tuple((c * 3 + grey) * 18 // 100 for c in (r, g, b))
    return solid


def outlined_cut(image, removed):
    """A copy without the "removed" area, with a dark edge along the cut."""
    result = image.copy()
    source = image.load()
    target = result.load()
    gone = removed.load()
    for y in range(image.height):
        for x in range(image.width):
            if gone[x, y]:
                target[x, y] = KEY
            elif not keyed(source[x, y]) and any(
                    0 <= x + dx < image.width and 0 <= y + dy < image.height
                    and gone[x + dx, y + dy] and not keyed(source[x + dx, y + dy])
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                target[x, y] = CUT_EDGE
    return result


def trimmed(image):
    solid = drained(image.copy())
    bounds = solid.getbbox()
    result = image.crop(bounds)
    mask = drained(result)
    return result, mask


def body(name, box, fall, neck=None):
    image = Image.open(ASSETS / f"{name}.bmp").convert("RGB")
    if box:
        image = image.crop(box)
    if fall == "back":
        return trimmed(image.transpose(Image.ROTATE_90))
    if fall == "belly":
        return trimmed(image.transpose(Image.FLIP_TOP_BOTTOM))
    polygon, degrees = neck
    inside = Image.new("1", image.size, 0)
    ImageDraw.Draw(inside).polygon(polygon, fill=1)
    # Everything but the neck stays with the body, rump and tail included.
    rest = outlined_cut(image, inside)
    torso, torso_mask = trimmed(rest.transpose(Image.FLIP_TOP_BOTTOM))
    outside = inside.point(lambda value: 0 if value else 1, "1")
    head, head_mask = trimmed(
        outlined_cut(image, outside).rotate(-degrees, resample=Image.NEAREST,
                                            expand=True, fillcolor=KEY))
    overlap = 9
    width = torso.width + head.width - overlap
    height = max(torso.height, head.height)
    result = Image.new("RGB", (width, height), KEY)
    mask = Image.new("1", (width, height), 0)
    # The body goes on last, covering where the neck joins it.
    for piece, piece_mask, x in ((head, head_mask, torso.width - overlap),
                                 (torso, torso_mask, 0)):
        result.paste(piece, (x, height - piece.height), piece_mask)
        mask.paste(1, (x, height - piece.height), piece_mask)
    return result, mask


def cell(name, box, fall, neck=None):
    corpse, mask = body(name, box, fall, neck)
    image = Image.new("RGB", (CELL_W, CELL_H), KEY)
    draw = ImageDraw.Draw(image)
    width = min(CELL_W - 4, corpse.width * 9 // 10 + 6)
    left = (CELL_W - width) // 2
    draw.ellipse((left, CELL_H - 12, left + width, CELL_H - 1), fill=POOL_DARK)
    draw.ellipse((left + width // 5, CELL_H - 10, left + width * 4 // 5,
                  CELL_H - 3), fill=POOL)
    for offset, height in ((-3, 7), (width + 2, 5), (width // 3, 13)):
        x, y = left + offset, CELL_H - height
        draw.rectangle((x, y, x + 1, y + 1), fill=POOL_DARK)
    image.paste(corpse, ((CELL_W - corpse.width) // 2,
                         CELL_H - 4 - corpse.height), mask)
    return image


def main():
    sheet = Image.new("RGB", (CELL_W, CELL_H * len(SOURCES)), KEY)
    for index, source in enumerate(SOURCES):
        sheet.paste(cell(*source), (0, index * CELL_H))
    # The loader needs an uncompressed 8-bit palette: 255 colours plus the key.
    pixels = list(sheet.getdata())
    solid = [p for p in pixels if p != KEY]
    strip = Image.new("RGB", (len(solid), 1))
    strip.putdata(solid)
    reduced = strip.quantize(colors=255, method=Image.MEDIANCUT,
                             dither=Image.Dither.NONE)
    palette = reduced.getpalette()[:255 * 3]
    for index in range(len(palette) // 3):
        if keyed(tuple(palette[index * 3:index * 3 + 3])):
            palette[index * 3 + 1] = 8
    palette += [0] * (255 * 3 - len(palette)) + list(KEY)
    chosen = iter(reduced.getdata())
    result = Image.new("P", sheet.size, 255)
    result.putpalette(palette)
    result.putdata([255 if p == KEY else next(chosen) for p in pixels])
    result.save(OUT, format="BMP")
    print(f"wrote {OUT}")


if __name__ == "__main__":
    main()
