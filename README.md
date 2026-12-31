# RCA Studio II and III

An emulator of the RCA Studio II, the games console of 1977, and of its relatives, for the Olimex ESP32-P4-PC board and the PC.

It is four consoles :

| | |
| --- | --- |
| **Studio II** | Black and white, with a beep |
| **Studio III** | In colour, with a tone. RCA designed it, and others sold it : the Conic M-1200, for one |
| **Studio III PAL** | The European one, which was the Victory MPT-02 and others |
| **Visicom COM-100** | Toshiba's, for Japan, with a colour picture of its own |

It has the games that are built in, cartridges, both keypads, the CLEAR key, and a debugger. Eight games that Paul Robson wrote for the Studio II are in `software`, with their sources : Hockey, Space Invaders, Combat, Asteroids, Berzerk, Kaboom, Pacman and Scramble.

**It needs the consoles' ROMs, which aren't here** : see [the ROMs](documents/roms.md).

| | |
| --- | --- |
| [Installing it](documents/install.md) | On the board, Linux or Windows |
| [The ROMs](documents/roms.md) | Which it needs, and where they go |
| [Using it](documents/usage.md) | The keys, the menu, cartridges, and building it |
| [Enhancements](documents/enhancements.md) | What the real ones didn't have |
| [Limits](documents/limits.md) | What it doesn't do |
| [The cartridge format](documents/st2format.md) | For making your own |
| [Controlling it from the PC](documents/control.md) | `control.py` |
| [What it was checked with](documents/validation.md) | |
| [To do](documents/todo.md) | |

`documents/components` describes the parts, and `documents/development` how it is worked on.

By Paul Robson and claude.ai. The licence is MIT : see [LICENSE](LICENSE), and [NOTICE](NOTICE) for the parts by others.
