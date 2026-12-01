# SF3500 display, sound and gamepad glue

The C that connects the game to the handheld. `zombie_host.c` calls it, and
`build_mips.sh` compiles it into the game.

| Files | What they do | Origin |
|---|---|---|
| `hwdisp.c`, `hwdisp.h`, `joykey.c`, `joykey.h`, `tfenv.h` | Display and gamepad | Derived from TreeFrogUI's pico286 SF3000 patch |
| `hwaudio.c`, `hwaudio.h` | Sound output | Follows picoarch (by way of TreeFrogUI), as used by this author's other SF3500 ports |

`tfenv.h` loads the device driver that TreeFrogUI names in
`/tmp/tfdevice.env`, falling back to the SF3500 driver. The driver itself is
part of the device's software and is not included here. This port has been
tested on the SF3500 only.

The code is shared with other ports, so some comments describe those. To build
against a different copy, set `HW_ROOT`.
