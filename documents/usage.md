# Using it

It is an RCA Studio II, a Studio III or a Visicom COM-100 : a CDP1802 at 1.76MHz, 64 x 32 pixels, a beep and two keypads. It needs ROMs : `roms.md`.

**A console with nothing in it shows almost nothing**, as they did : a blank screen, or one dot. It is waiting for you to choose a game, by its number on the left keypad.

## Playing

1. Choose the console, with "Console" in the menu (Ctrl-F11).
2. Put a cartridge in, with "Cartridge" in the menu (Ctrl-F11), or leave it empty for the games that are built in.
3. Press a number on the left keypad, usually 1. Some cartridges start by themselves, and some ask.
4. To choose another, press CLEAR, which is **Delete** or **Backspace**, and then its number.

| The games that are built in | |
| --- | --- |
| Studio II | 1 Doodle, 2 Patterns, 3 Bowling, 4 Freeway, 5 Addition |
| Studio III | 1 Doodle, 2 Patterns, 3 Bowling, and 4 or 5 Blackjack, for one or two |
| Visicom | 2 is bowling, 4 a road, and 7 sums |

## The keypads

They go by where the keys are, not what is on them, so 5 on the left keypad is `W`.

| The keypad | Left (A) | Right (B) | Or, right |
| --- | --- | --- | --- |
| `1 2 3` | `1 2 3` | `7 8 9` | The numeric keypad's `7 8 9` |
| `4 5 6` | `Q W E` | `U I O` | `4 5 6` |
| `7 8 9` | `A S D` | `J K L` | `1 2 3` |
| `0` | `X` | `,` | `0` |

Most games move with 2, 4, 6 and 8, and use 0 or 5 to fire or to start.

**A gamepad** is a keypad : the first is the left one, unless "Gamepads" in the menu says otherwise. Its stick or pad is 2, 4, 6 and 8, and 1, 3, 7 and 9 between them. The bottom button is 5, the right one 0, the left one 1 and the top one 3. Start is CLEAR.

## The eight games in `software`

They are from https://github.com/paulscottrobson/studio2-games, which has the Visicom's versions of some.

| | |
| --- | --- |
| `hockey.st2` | 1 Hockey, 2 Soccer, 3 Pong or 4 Squash, then 8 Easy or 9 Hard. 0 serves, and 2 and 8 move the bats, on each keypad |
| `invaders.st2` | 0 starts. 4 and 6 move, and 0 fires |
| `combat.st2` | It asks for a game's number, on the right keypad, and its 0 starts. Each player has 2, 4, 6 and 8, and 0 fires |
| `asteroids.st2` | The left pad's 5 starts each level. 4 and 6 turn, 2 moves and 0 fires, on either pad |
| `berzerk.st2` | The left pad's 5 starts each level, and its other keys, 1 to 9, move the eight ways. The right pad's 0 fires |
| `kaboom.st2` | On the left pad, 0 starts, and 4 and 6 move |
| `pacman.st2` | On the left pad, 0 starts, 2 is up, and 4 and 6 are left and right. The right pad's 8 is down |
| `scramble.st2` | 2, 4 or 6 for easy, medium or hard, then 6 starts each level. 2 is up, 8 down and 4 brakes. 0 fires, or drops a bomb if 4 is down |

## On a PC

```
make -C source/studio2 emulator
build/studio2 -cart software/invaders.st2
```

It needs a C compiler, CMake and SDL3. `build/studio2 --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-console <name>` | `ii`, `iii`, `pal` (the European Studio III) or `visicom` |
| `-start <file>` | A cartridge on the storage |
| `-cart <file>` | The same, from anywhere on the PC. `-load` does it too |
| `-load <file>@<address>` | Any file, put in memory at that address, in hexadecimal |
| `-turbo` | The CDP1802 as fast as there is time for |
| `-speed <n>` | Times real speed, 0.25 to 16. 0 is flat out |
| `-mute` | No sound |
| `-hold <key>@<from>-<to>` | Hold a key, from one time to another in milliseconds. `L5` is the left keypad's 5 |
| `-debug` | Start in the debugger |
| `-frames <n>` `-screenshot <file>` `-dump <file>` `-samples <file>` | Run for so long, then save the picture, the memory or the sound |
| `-storage <dir>` `-headless` `-control [port]` | Where the "SD card" is, no window, and `control.py` |

## Cartridges

"Cartridge", in the menu, lists them, with their titles. RETURN starts one. A letter goes to the next name that starts with it. ESC closes the list. They are `.st2` files, or plain copies of the ROM, `.bin` or `.rom`. A file in red isn't a good one, and its title says why.

It looks in `/software/rca-studio-ii` first. The last one chosen here is in again the next time, until "Take it out".

A Visicom's cartridge makes the console a Visicom, and any other makes a Visicom a Studio II. **Nothing says whether one is for the Studio II or the III**, so choose : one for the III has no colour on a II, and may not run. Those for the II run on a III, in white.

## The emulator's own keys

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Delete, Backspace | CLEAR |
| Scroll Lock | The debugger |
| Ctrl-F12 | Turbo |
| Ctrl-Escape | Restart, as if it was turned off and on |

## The menu

Arrow keys move and change, and RETURN chooses. The console stops while it is open. What you choose is kept in `studio2.cfg`, which is in `/software/rca-studio-ii` on the board.

- **Console** : it turns off and on when this changes. Those that there is no ROM for are missed out.
- **CDP1802** : "Turbo" gives it all the time that there is. The picture and the tone keep their speed.
- **Speed** : of everything. It isn't kept.
- **Gamepads** : which keypad the first one is.

## The debugger

It shows the registers, the program and memory. `LN` is the line of the picture that it is on, `ON` whether the display is on, `BG` the background, `TN` the tone and `KEY` the key that is being looked at.

| | |
| --- | --- |
| F1 | Restart |
| F2 | Go back to where it is |
| F5, Escape, Scroll Lock | Run |
| F7 | One instruction |
| F8 | The same, but all of a routine that it calls |
| F9 | A breakpoint, or none |
| 0-9, A-F | The program's address. With Shift, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab | The picture, while it is held |

## Making a cartridge

`st2format.md` has the format, and `development/hardware.md` what the consoles have. The sources in `software` show how it is done.

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts cartridges, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py shot   save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
