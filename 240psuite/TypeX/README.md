# 240p Test Suite for the Taito Type X and Type X2

A Windows XP version of the suite, ported from the Wii one. It uses the same
patterns and tests, drawn with Direct3D 9, and reads the cabinet's panel from its
JVS I/O board. It also runs on any other PC with Windows XP SP2 or newer.

## Installing

`make dist` creates the folder `dist/240p Test Suite`. Copy it to the drive where
the games are:

    E:\240p Test Suite\Game\game.exe

The TTXMulti and TTX2Multi launchers list it with the other titles, `240p.png` and
`TypeXmulti\config.ini` are for them. Nothing needs to be installed in Windows. The folder should be writable, since that is where the
program keeps its settings (`options.ini`), a log (`240psuite.log`) and screenshots.

## Controls

| Panel | Keyboard | |
|---|---|---|
| Stick | Arrows | Move |
| B1 | Z, Enter | Select |
| B2 | X, Esc | Back |
| B3, B4 | C, V | X and Y of the console versions |
| B5, B6 | B, N | L and R of the console versions |
| START, TEST | 1, F1 | Menu and help |
| | F12 | Save a screenshot |

With less than six buttons, hold START and move the stick: left is B5, right is B6,
up is B3 and down is B4. Player 2's buttons 1 to 4 also work as B5, B6, B4 and B3.
Game pads work as well if they are connected when the program starts.

## Video modes

| Mode | |
|---|---|
| 240p | 320x240, if the display driver has that mode. Stock drivers send each line twice, so that the signal is 31khz. It is a real 15khz 240p signal only if the driver was set up for it |
| 480p scaled 240p | 640x480, the default. Each pixel is drawn as 2x2, with optional scanlines |
| 480p 1:1 | 640x480 with 480p patterns where they exist |
| Other resolutions | The same two options in any mode the driver has at 60hz, for cabinets with LCD panels |

Scaling is always by whole numbers and without filtering. After changing the mode
it goes back by itself in ten seconds unless you press B1 to keep it. **An arcade
monitor can be damaged by a signal it does not support**, so choose accordingly.

Interlaced modes are not supported. The PAL modes and the tools for console
hardware are not included.

## Settings

`options.ini` is created on the first run:

- `JVSPort`: `COM2` is where the Type X and Type X2 have the I/O board. Leave it
  empty to not use JVS.
- `VideoMode`, `PanelWidth`, `PanelHeight`: the last mode that was kept. Delete the
  file to go back to 640x480.

`game.exe -window` runs in a window.

If the panel does not work, *Hardware tools > Input Test* shows what the board
reports, and `240psuite.log` says how far the connection got.

## Building

With [MSYS2](https://www.msys2.org), from the MINGW32 shell:

    pacman -S make mingw-w64-i686-gcc mingw-w64-i686-zlib
    make
    make check

`make check` should list subsystem 5.1 and only `GDI32`, `KERNEL32`, `msvcrt`,
`USER32` and `WINMM`. Direct3D and DirectSound are loaded when the program starts.

The images, the beep and most help pages are taken from `../Wii/240pSuite`, so that
folder is needed too. The help pages that are different are in `help`.

| File | |
|---|---|
| `patterns.c`, `tests.c`, `menu.c`, `help.c`, `font.c` | From the Wii version, changed as little as possible |
| `video.c`, `image.c`, `png.c` | Direct3D 9, display modes, frame timing |
| `controller.c`, `jvs.c` | Panel, keyboard and game pads |
| `sound.c` | DirectSound |
| `hardware.c` | Display information and input test |

JVS is handled by [jvsio](https://github.com/toyoshim/jvsio), by Takashi Toyoshima
(BSD 3-Clause), in `deps/jvsio`.

## Known limits

- The frame rate, and so the speed of the tests, is the refresh rate of the mode.
  *Display Information* shows the measured one.
- The tone of the Audio Sync Test is placed using the position reported by the sound
  card. It has not been measured on a real Type X, where it may be off by a frame or
  two.
