# Changes

Newest first.

## 1st January 2027 : version 1.4

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.3

- **On the SD card, everything but the ROMs is in `/software/rca-studio-ii`**, which was `/rca-studio-ii`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/rca-studio-ii`.
- **The function keys are the computer's own again** : of those that controlled the emulator only Ctrl-F12 (turbo) is left, and the rest is in the menu (Print Screen).
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 31st December 2026 : version 1.2

- Asteroids, Berzerk, Kaboom, Pacman and Scramble are with it as well.

## 31st December 2026 : version 1.1

- Hockey, Space Invaders and Combat are the current versions, from https://github.com/paulscottrobson/studio2-games. Those in 1.0 were from 2000, and Hockey and Combat flashed white, as they would on a real one : they had 3 cycle instructions. The emulator is the same.

## 31st December 2026 : version 1.0

- The first version.
