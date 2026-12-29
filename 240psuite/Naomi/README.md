# 240p Test Suite for the Sega Naomi and Naomi 2

The Dreamcast version of the suite as an image for a NetDIMM, controlled from the
arcade panel. Both machines have the same processor, video and sound chips, so it is
built from the same sources in `../Dreamcast/PVR`; only what is different is here.

## Video modes

The signal follows **DIP switch 1** of the board, the same as in games:

| DIP switch 1 | Signal | Modes |
|---|---|---|
| ON | 15khz | 240p, 480i with scaled 240p patterns, 480i 1:1 |
| OFF | 31khz | 480p with scaled 240p patterns and scanlines, 480p 1:1 |

**An arcade monitor can be damaged by a signal it does not support**, so set the switch
for the monitor before turning the board on. Modes that do not match the switch can't be
selected. If it is moved later, the suite changes to the other signal after about two
seconds.

There are no PAL modes.

## Controls

| Panel | |
|---|---|
| Stick | Move |
| B1 | Select |
| B2, SERVICE | Back |
| B3, B4 | X and Y of the console versions |
| B5, B6 | L and R of the console versions |
| START, TEST | Menu and help |

With less than six buttons, hold START and move the stick: left is B5, right is B6,
up is B3 and down is B4. Player 2's buttons 1 to 4 also work as B5, B6, B4 and B3.

*Hardware Tests > Input Test* shows every switch, coin slot and analog channel that the
I/O board reports, and *Display Information* shows the signal that is being sent.

## Loading it

Send `240psuite-naomi.bin` to the NetDIMM as any other netboot image:

    make netboot IP=192.168.1.2

or with the tool you already use for it. The NetDIMM must already be set up for network
booting, including the PIC that is used for that.

*BIOS Test Menu*, in the START menu, leaves the suite. *EXIT* in that menu starts it
again for as long as the NetDIMM keeps it in memory.

## Building

It needs [KallistiOS](https://github.com/KallistiOS/KallistiOS) built for the Naomi. This
was tested with commit `8829b836` and its stable toolchain, on Ubuntu:

1. Build the compiler with `utils/kos-chain`, as explained in its README.
2. Copy `doc/environ.sh.sample` to `environ.sh`, set the paths and
   `export KOS_SUBARCH="naomi"`, and load it with `source environ.sh`. Use a separate
   copy of KallistiOS if you also build Dreamcast programs, since both have the same
   file names.
3. Run `make` in the folder of KallistiOS. The tool that makes the image needs the
   package `libelf-dev`.
4. Run `make zlib libkmg` in [kos-ports](https://github.com/KallistiOS/kos-ports).
5. Run `make` here. The result is `240psuite-naomi.bin`.

| File | |
|---|---|
| `source/naomi.c` | Choice of the video signal, and the panel |
| `source/pages.c` | Hardware menu, options, video modes, display information, input test |
| `help` | Help pages that are different, and `buttons.sed`, which changes the names of the buttons in the other ones |

In the Dreamcast sources, the parts that change are inside `#ifdef __NAOMI__`.

KallistiOS always uses 31khz in the Naomi. The functions that set the video mode are
replaced when linking (`WRAP` in the `Makefile`), so it does not need to be patched.

An image can't be larger than about 12 MB, since the BIOS has its stack there when it
starts the program. The `Makefile` checks it. That is why MDFourier only has the 44100hz
samples.

## Known limits

- It was tested in Flycast with the original BIOS, with both positions of the switch. It
  has not been tested on a real board yet: neither the 15khz signal, nor the panel, nor
  the timing of the sound, nor a Naomi 2.
- Options are not saved.
- The panel is read about 30 times per second, so in *Timing & Reflex* presses can arrive
  one or two frames later than in a Dreamcast.
- Not included: microphone tests, PAL modes, and everything for the VMU and other
  Dreamcast peripherals.
