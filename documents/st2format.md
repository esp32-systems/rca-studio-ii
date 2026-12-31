# Cartridges

## `.st2`

The format that other emulators use too. A header of 256 bytes, then up to 64 pages of 256 bytes.

| Offset | |
| --- | --- |
| 0 | `RCA2` |
| 4 | How many 256s the file has, with the header : 2 to 65 |
| 5 | 1 |
| 8 | The author's initials, and the dumper's |
| 16 | The catalogue number, 10 characters |
| 32 | The title, 32 characters |
| 64 | A byte for each page : where it goes, divided by 256. `04` is 0400 |

- Pages can go anywhere, over what is built in too. `00` is only page 0 if it is the first in the table : later it means that there is nothing there.
- Some files have fewer pages than they say. What there is is used.

## Plain files

Any other file, `.bin` or `.rom`, is taken to be a copy of a cartridge from 0400 on. 0800 to 0BFF of it aren't used, as the RAM is there. If the console is a Visicom, it is from 0800, and up to 2K.

## Writing one

A Studio II cartridge starts at 0400, with instructions of the ROM's interpreter, not the CDP1802's. `software/hockey.asm` shows how to go straight from those to machine code. `development/hardware.md` has the memory and the ports.

- **2K is the most**, at 0400 to 07FF and 0C00 to 0FFF.
- The games that are built in go when a cartridge is in, but the interpreter, at 0000 to 03FF, stays.
