#!/usr/bin/env python3
"""Remove the magenta halo from paletted sprite sheets.

Art generated on a magenta background has soft edges: each edge pixel is a blend
of the sprite's colour and the (255, 0, 255) backdrop. The H.OS host only treats
the exact key colour as see-through, so the blends showed as a magenta outline.

For each tinted palette entry this estimates the backdrop's share of the blend.
Mostly backdrop becomes the key colour; otherwise the backdrop is subtracted,
which recovers the sprite's own edge colour and keeps thin details intact.

Only palette entries are rewritten, so dimensions, pixel data, and the
uncompressed 8-bit format the loader requires are untouched. Running it again
changes nothing.

    python3 zinc/tools/defringe.py zinc/assets/*.bmp
"""

import struct
import sys

KEY = (255, 0, 255)
# How far red and blue must both exceed green before a colour counts as tinted,
# and how close to each other they must be. Reds, browns and blues fail one of
# the two tests.
TINT_MINIMUM = 40
TINT_BALANCE = 70


def clamp(value):
    return max(0, min(255, int(round(value))))


def is_key_on_device(rgb):
    """True if the colour collapses to the key in the host's RGB565."""
    r, g, b = rgb
    return r >> 3 == 31 and g >> 2 == 0 and b >> 3 == 31


def clean(rgb):
    r, g, b = rgb
    if is_key_on_device(rgb):
        return rgb
    excess = min(r, b) - g
    if excess < TINT_MINIMUM or abs(r - b) > TINT_BALANCE:
        return rgb
    share = excess / 255.0
    if share >= 0.5:
        return KEY
    keep = 1.0 - share
    return (clamp((r - 255 * share) / keep), clamp(g / keep),
            clamp((b - 255 * share) / keep))


def process(path):
    with open(path, "rb") as handle:
        data = bytearray(handle.read())
    if data[:2] != b"BM":
        raise ValueError("not a BMP file")
    header_size = struct.unpack_from("<I", data, 14)[0]
    bits = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    if bits != 8 or compression != 0:
        raise ValueError("expected an uncompressed 8-bit BMP")
    colours = struct.unpack_from("<I", data, 46)[0] or 256
    changed = 0
    for index in range(colours):
        offset = 14 + header_size + index * 4
        b, g, r = data[offset:offset + 3]
        new = clean((r, g, b))
        if new != (r, g, b):
            data[offset:offset + 3] = bytes((new[2], new[1], new[0]))
            changed += 1
    if changed:
        with open(path, "wb") as handle:
            handle.write(data)
    return changed


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for name in sys.argv[1:]:
        print(f"{name}: {process(name)} palette entries cleaned")
