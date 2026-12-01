# Zombie Attack — Zinc MIPS Port

This repository contains the Zinc rewrite of the original Zombie Attack game
for H.OS MIPS handhelds, including the SF3500 target.

- Zinc game logic: [`zinc/src/zombie_game.zc`](zinc/src/zombie_game.zc)
- SF3500/H.OS host boundary: [`zinc/src/zombie_host.c`](zinc/src/zombie_host.c)
- Enhanced assets: [`zinc/assets/`](zinc/assets/)
- Build/deployment package: [`zinc/build_mips.sh`](zinc/build_mips.sh)
- Mode and feature history: [`Notes/original-vs-modes.md`](Notes/original-vs-modes.md)

Build with the accessible SF3500 Buildroot toolchain:

```sh
./zinc/build_mips.sh
```

The generated PortMaster-style package is written to `zinc/dist/roms/ports/`.
The original reference source and data remain under `Installer/ZombieAttack/`,
without the sound samples.

## Sounds

Classic Game plays sounds made for this port by
[`zinc/tools/make_sounds.py`](zinc/tools/make_sounds.py) and kept in
[`zinc/sounds/`](zinc/sounds/). The 2009 game's samples are not covered by its
licence and are not included. You can add your own copies on the SD card for the
original sound: see [Original sounds](zinc/README.md#original-sounds-optional).

## Licence and credits

Based on Zombie Attack by Kamil Pawlowski. The port is free software under the
GNU GPL, version 3 or later (see [`LICENSE`](LICENSE)). [`NOTICE.md`](NOTICE.md)
gives the credits and says where the art and sounds come from.
