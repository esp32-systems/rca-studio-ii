# The ROMs

Each console needs its own. They aren't in the repository, or built in.

## Where they go

**In `/systems/roms/rca-studio-ii` on the SD card.** Make the two directories, and put them there, with these names. **The Studio II's is needed**, and the others only for their consoles.

- If the Studio II's is missing, or is the wrong size, the display says so. It starts by itself when it is there.
- Or send them from the PC to a board that is running, even one that is waiting : put them in `build/roms/rca-studio-ii`, then `python3 source/scripts/control.py roms`.
- **On the PC** the "SD card" is the `-storage` directory, or the one that you are in, so it is `systems/roms/rca-studio-ii/` in that. If they aren't there, `roms/rca-studio-ii/` beside the program is looked in.

## What is needed

| File | Bytes | Console | SHA-256 |
| --- | --- | --- | --- |
| `studio2.rom` | 2048 | Studio II | `1e7ae3cd972eb39681e6c6df5f1ac6f7d86c9e59788e40d6b4c948375e9ca5f7` |
| `studio3_ntsc.bin` | 4096 | Studio III | `a0d6c1852fb407f86d25c802441ff15ec7fd041683c6a9ae0d23db0ca0df8c0b` |
| `studio3_pal.bin` | 4096 | Studio III PAL | `e90cb0c5be993689a2d4fa03e664f5943967160153520d435391aaefff06da35` |
| `visicom.rom` | 2048 | Visicom COM-100 | `7a95530b9be7fe487e027a5ea7ffe4a7561762cc3fc8cdc535d6f36e5f23c8a0` |

- Emma 02, another emulator, has all of them, with those names. But its `studio2.rom` is a text file, of 5773 bytes, which won't do. The plain one is also known as `RCA Studio II BIOS (1976)(RCA).bin`.
- MAME has the Studio II's in four pieces : `84932.ic11`, `84933.ic12`, `85456.ic13` and `85457.ic14`, joined in that order.
- The Studio III's have 1K in the middle that isn't used, from 0800, as they are laid out as the console has them.

## May they be published ?

Nothing was found that says so. They are RCA's and Toshiba's, so they aren't here.
