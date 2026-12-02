# Licence and credits

## Licence

This port of Zombie Attack is free software under the GNU General Public License,
version 3 or later. The full text is in [`LICENSE`](LICENSE). It comes with no
warranty.

That licence covers the game code and the work added for this port, including its
artwork and sounds. The third-party code listed here keeps its own terms. The
original game's sound samples are not covered by it, and are not included (see
below).

## The original game

**Zombie Attack** ("prealfa demo", 2009) is by **Kamil Pawlowski**.
Project pages: <https://zombie-attack.sourceforge.net/> and
<https://sourceforge.net/projects/zombie-attack/>.

The original source and data are kept unchanged in
[`Installer/ZombieAttack/`](Installer/ZombieAttack/), apart from the sound
samples, which were removed. This port is a modified
version, made in 2026: the game was rewritten from C and SDL into Zinc for H.OS
MIPS handhelds. Classic Game follows the original, with the differences listed in
[`Notes/original-vs-modes.md`](Notes/original-vs-modes.md). Enhanced Game adds
to it.

What the original project says about the licence of its code:

- The author's website: "This game is free software, licensing on GPL v3".
- The SourceForge project page lists GPL version 2.
- Of the 25 source files, 7 say GPL version 2 or later, 6 say version 3 or later
  (these carry the author's copyright line), and 12 have no notice.
- The release packages are labelled "GPL", and the source archive includes the
  text of GPL version 3 as `COPYING`.

Version 3 or later satisfies the per-file notices and matches the author's
website and `COPYING`.

## Original art and font

`bullet.bmp`, `commando.bmp`, `farm.bmp`, `font.bmp`, `icon.bmp`, `sky.bmp`,
`sunmoon.bmp` and `zombie.bmp`, with the other images in the original `Data`
folder, were committed to the project's version control under the user names
`kamil` and `kamilp11` (the project page lists the author as `kamilp11`) and
shipped in its GPL packages. We found no separate statement about the art or the
font, and no tags in the files naming another source (`icon.png` says only that
it was made with GIMP). We treat them as part of the game and covered by its
licence. That is our reading, not a separate statement by the author.

Classic Game uses this art. Enhanced Game uses the original farm, sky, sun and
moon and bullets alongside its own sprites.

## Original sound samples: not included

The author's website says:

> In the project I use sound samples from www.freesound.org based on creative
> commons license. Thank you guys I don't have microphone :)

It does not say which files these are, who recorded them, or which Creative
Commons licence applies. We found no list in the release packages, the files
carry no tags, and the project's code folder shows no credits file.

[Freesound originally licensed all its samples under Creative Commons Sampling
Plus](https://en.wikipedia.org/wiki/Freesound), and these files were added to the
project in March 2009. So samples taken from Freesound were most likely offered
under [Sampling Plus 1.0](https://creativecommons.org/licenses/sampling+/1.0/).
That is an inference from the dates. Among its terms: copies of a whole sample
may be shared only for **noncommercial** purposes, credit must be given, and it
may not be used to advertise anything other than a new work made from it.
Creative Commons retired the licence in 2011.

Those terms are not compatible with the GPL, and we cannot credit creators who
are not identified, so the port does not include the samples. Players who want
the original sound can copy them from the original project's own download; see
[Original sounds](zinc/README.md#original-sounds-optional) in the port's README.

Earlier commits of this repository did contain the files. If one of them is your
recording, please open an issue.

## Added for this port

Copyright (C) 2026 AthruZ (Kryptikone316), GPL version 3 or later:

- the Zinc game code and the C host in `zinc/src/`, apart from `zinc/src/sf3500/`;
- the artwork added for this port, in `zinc/assets/` (see below);
- the sounds in `zinc/sounds/`: thirteen that stand in for the original
  game's samples, and five more that only Enhanced Game plays (`enhanced/`).
  `zinc/tools/make_sounds.py` synthesizes them all from arithmetic and seeded
  noise; it reads and reuses no recording;
- the commando's dialogue, the menu font in `zinc/src/zombie_draw.zc`, the build
  scripts and the documentation.

**Box art.** The box art (`boxart.png`, made from `screenshot.png`), a
floppy-disk illustration with the game's logo, was made by AthruZ.

**Sprites.** The detailed sprites started as very rough placeholder drawings,
made by hand in KolourPaint. They were then transformed into the sprites the game
uses during AI-assisted development, with Python scripts using the imaging library
Pillow, and with ImageMagick for part of the process. The scripts for that step
are not in the repository.

**Other added artwork.** Scripts in [`zinc/tools/`](zinc/tools/), also using
Pillow, draw the zombie coyote, zombie rabbit and rescuing yeti, build the corpse
sheet from the living sprites, and draw the pickup and status icons.

## Third-party code

- **Zinc 1.3**, the compiler for the language the game is written in, is by
  Marc Kerbiquet: <https://tibleiz.net/zinc/>. Its source is in
  [`third_party/zinc-1.3/`](third_party/zinc-1.3/), unchanged from the
  `zinc-1.3-src.zip` archive; its own README still says "Zinc 1.0". That README
  says Zinc is licensed under the GNU General Public License, and its `COPYING`
  is version 2. The compiler sources in `src/` carry notices allowing version 2
  or any later version; the library and bootstrap files carry no notice. It is
  used to build the game and is not part of the device package. The game imports
  one Zinc library file, `base/types`, for type and constant declarations; no
  Zinc library functions are compiled into the game. The H.OS MIPS profile in
  `zinc/platform/` is not part of Zinc's archive; it was added for H.OS work and
  is covered by this port's licence.
- **SF3500 glue** in [`zinc/src/sf3500/`](zinc/src/sf3500/): `hwdisp.c`,
  `hwdisp.h`, `joykey.c`, `joykey.h` and `tfenv.h` are display and gamepad glue
  derived from TreeFrogUI's pico286 SF3000 patch. `hwaudio.c` and `hwaudio.h`
  are sound output glue following picoarch (by way of TreeFrogUI), as used by
  this author's other SF3500 ports.

The device's display and sound driver and its system libraries are not included.

## A nod

The yeti that comes with Time Stop is an affectionate nod to the yeti of Terry
Pratchett's Discworld. No text or art from the books is used. This project is not
affiliated with or endorsed by the author's estate or publishers.
