# Zombie Attack: a Zinc port for the SF3500

Kamil Pawlowski's **Zombie Attack** (2009), a farmyard shooter first written in
C and SDL, rewritten in the [Zinc](https://tibleiz.net/zinc/) programming
language for H.OS MIPS handhelds running TreeFrogUI. It has been tested on the
SF3500 only.

The port is also a test of Zinc on MIPS: most of the game is written in it.

## Two games in one

- **Classic Game** follows the original's rules, art and timing, with a few
  deliberate differences, such as pause and zombies that can hurt you. They are
  listed in [`Notes/original-vs-modes.md`](Notes/original-vs-modes.md).
- **Enhanced Game** is an endless version with new artwork, more kinds of
  zombie (people and farm animals), five ranks for each upgrade, helpers,
  pickups and a commando who has things to say.

[`zinc/README.md`](zinc/README.md) describes both in detail.

## Controls

| Button | Action |
|---|---|
| D-pad | Move, and choose in menus |
| A | Fire, or select |
| B | Cancel the upgrade menu |
| Start | Pause or resume |
| L1 / R1 | Turn the How To Play pages |
| Select + Start | Emergency exit to the launcher |

## Installing

Build the game (below), then copy everything inside `zinc/dist/roms/ports/`,
including the hidden `.res` folder (box art), into `roms/ports/` on the SD card.
Start **Zombie Attack** from the Ports list. Nothing else is needed on the
device: no Zinc, only the system libraries and display driver it already has.

The package holds no scores or settings, so copying a new build over an old one
keeps yours.

## Building

You need:

- **Linux**, with a `gcc` that can build 32-bit programs (`-m32`; on Debian and
  Ubuntu, install `gcc-multilib`). It builds the Zinc compiler from the source
  in [`third_party/zinc-1.3/`](third_party/zinc-1.3/).
- **An SF3500 MIPS toolchain**, which is not included. The port is built with
  Codescape GNU Tools 2018.09-02 for MIPS MTI Linux (GCC 6.3.0) and a
  little-endian MIPS32r2 hard-float sysroot with glibc 2.20. The script expects
  a Buildroot-style `host` directory, containing
  `bin/mips-mti-linux-gnu-gcc` and `mipsel-buildroot-linux-gnu/sysroot`.

Then:

```sh
SF3500_TC=/path/to/toolchain/host sh zinc/build_mips.sh
```

The package is written to `zinc/dist/roms/ports/`.

To avoid typing the path each time, create `zinc/build.local.sh`, which Git
ignores:

```sh
SF3500_TC=${SF3500_TC:-/path/to/toolchain/host}
```

Other settings the script reads:

| Setting | Use |
|---|---|
| `MIPS_PREFIX`, `SYSROOT` | A toolchain laid out differently; set both instead of `SF3500_TC` |
| `HOST_CC` | The host compiler used to build Zinc (default `gcc`) |
| `ZC` | An existing 32-bit Zinc compiler to use instead of building one |
| `ZINC_ROOT`, `ZINC_PLATFORM` | Another copy of Zinc, or another platform profile |
| `HW_ROOT` | Another copy of the SF3500 display, sound and gamepad glue |

The art and sounds are committed, so the build needs no Python.

## How Zinc is used

Zinc is a low-level language by Marc Kerbiquet. Its compiler, `zc`, turns Zinc
source into C. The script then compiles that C with the MIPS toolchain and links
it with a small C host:

```
zinc/src/*.zc  --zc-->  zombie_game.c  --MIPS gcc-->  zombie-attack.mipsel
                        zombie_host.c and the SF3500 glue --^
```

Nearly all of the game is Zinc, about 8,500 lines in five files:

| File | What it holds |
|---|---|
| [`zombie_game.zc`](zinc/src/zombie_game.zc) | The rules of both games, the menus' logic and the main loop |
| [`zombie_draw.zc`](zinc/src/zombie_draw.zc) | Every picture: sprites, HUD, menus, panels, both fonts and the speech bubble |
| [`zombie_dialogue.zc`](zinc/src/zombie_dialogue.zc) | What the commando says |
| [`zombie_store.zc`](zinc/src/zombie_store.zc) | The saved settings and best scores |
| [`zombie_text.zc`](zinc/src/zombie_text.zc) | Small text helpers |

[`zombie_host.c`](zinc/src/zombie_host.c), about 800 lines, is left with what
Zinc cannot do on its own: loading the art and sounds from their files, the
screen and the pixel operations on it (fill, copy part of a sheet with a flip or
a tint, or in one colour), the layer under the sprites, the sound mixer, the
gamepad, the clock, and reading and writing a named file. The SF3500 display,
sound and gamepad glue under it is C as well.

The game imports one file from Zinc's library, `base/types`, for type and
constant declarations. No Zinc library code is compiled into it, so nothing from
Zinc has to travel with the finished game.

Things we learned while using it for this target:

- **Pointer size:** `zc` takes it from how `zc` itself was built, so build it as
  a 32-bit program. [`zinc/platform/`](zinc/platform/) holds the 32-bit profile
  added for H.OS.
- **Errors:** `zc` exits with status 0 even after a source error. The build
  script checks its output instead.
- **Names:** `return` and `end` cannot be used as words inside identifiers.
- **Calling C:** a Zinc `long` is 8 bytes, while a C `long` on this target is 4.
  Do not use one for the other across the boundary.

## What's here

| Path | Contents |
|---|---|
| [`zinc/src/`](zinc/src/) | The game, the C host and the [SF3500 glue](zinc/src/sf3500/) |
| [`zinc/assets/`](zinc/assets/) | Enhanced Game artwork |
| [`zinc/sounds/`](zinc/sounds/) | The sounds, and in `enhanced/` the five only Enhanced Game plays |
| [`zinc/tools/`](zinc/tools/) | Python scripts that make some of the art and the sounds |
| [`zinc/platform/`](zinc/platform/) | The Zinc profile for H.OS MIPS |
| [`zinc/build_mips.sh`](zinc/build_mips.sh) | Build and packaging |
| [`third_party/zinc-1.3/`](third_party/zinc-1.3/) | The Zinc compiler and library source, unchanged |
| [`Installer/ZombieAttack/`](Installer/ZombieAttack/) | The original source and data, without its sound samples |
| [`Notes/`](Notes/) | Mode differences and change history |

## Sounds

Both games play sounds made for this port by
[`zinc/tools/make_sounds.py`](zinc/tools/make_sounds.py). The 2009 game's samples
are not covered by its licence and are not included. You can add your own copies
on the SD card for the original sound: see
[Original sounds](zinc/README.md#original-sounds-optional).

## Licence and credits

Based on Zombie Attack by Kamil Pawlowski. The port is free software under the
GNU GPL, version 3 or later (see [`LICENSE`](LICENSE)). Zinc is by Marc
Kerbiquet, under its own GPL terms. [`NOTICE.md`](NOTICE.md) gives the full
credits and says where the art and sounds come from.
