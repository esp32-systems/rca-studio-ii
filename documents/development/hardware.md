# The hardware

| | Studio II | Studio III | Studio III PAL | Visicom COM-100 |
| --- | --- | --- | --- | --- |
| Clock | 1.76MHz | 1.76MHz | 1.75MHz | 1.79MHz |
| Video chip | CDP1861 | CDP1861 and CDP1862 | CDP1864 | CDP1861, and its own colour |
| Lines in a field | 262 | 262 | 312 | 262 |
| Fields a second | 60 | 60 | 50 | 61 |
| Lines of the picture | 128 : 32 rows of 4 | 128 | 192 : 32 rows of 6 | 128 |
| Sound | A 555, on Q | CDP1863 | The CDP1864's | On Q |
| RAM | 512 bytes | 512, and 64 of colour | The same | 512, and 256 |

## Memory

| | Studio II | Studio III | Visicom |
| --- | --- | --- | --- |
| 0000 | The interpreter, 1K | The same | ROM, 2K |
| 0400 | The games, or a cartridge | The same | |
| 0800 | RAM. The picture is usually 0900-09FF | The same | A cartridge, to 0FFF |
| 0B00 | - | Colours, 0B00-0B3F, four times | |
| 0C00 | RAM again, or a cartridge | More games, or a cartridge | |
| 1000 | RAM again, every 1K | The same | RAM. The picture is 1100-11FF, and 1300-13FF its second plane |

**The Studio III's colours** : one for each 8 pixels across and 4 rows. It is at 0B00 + ((address & E0) >> 2) + (address & 7). Bit 0 is red, bit 1 blue and bit 2 green. All pixels are white until something is written there.

**The Visicom's** : a pixel's two bits, one from each plane, choose from 4 colours.

## Ports

| | Studio II | Studio III | Visicom |
| --- | --- | --- | --- |
| INP 1 | The display on | The display on | - |
| OUT 1 | - | The next background (blue, black, green, red), and the display on | The display on |
| OUT 2 | Bits 0-3 choose a key | The same | The same |
| INP 4 | - | The display off | - |
| OUT 4 | - | The tone : clock / (64 x (N + 1)) Hz | - |
| EF1 | The video chip's | | |
| EF3, EF4 | The key is down : left (A), right (B) | | |
| Q | The sound on | | |

CLEAR resets the CDP1802 and the video chip. The RAM stays as it is.

## The video chip

A line is 14 machine cycles, and in each line of the picture it takes 8 bytes by DMA, from R0. The other 6 are three instructions, which put R0 back, so that each row is shown 4 times.

- The interrupt is asked for 2 lines before the picture, for those 2 lines, if the display is on.
- EF1 is asserted in the 4 lines before the picture, and in its last 4.
- DMA is asked for from cycle 2 of a line until cycle 10. It starts when the CPU has finished its instruction.
- **At cycle 0, if the CPU isn't executing, the line is a cycle shorter.** That puts them in step : an instruction is a fetch and an execute, 2 cycles, and the line is then an even number of them. A long branch is 3.
- From the interrupt being taken to the first DMA is 29 cycles, so an interrupt routine has just that to set R0. A 3 cycle instruction just before the interrupt leaves it a cycle or two short, which is why RCA said not to use them in a program with a display (the exception is `NOP` in the interrupt routine). With the Studio II's ROM the first row is then sent from the end of the memory of the last picture, and so are the rest.

## The Studio II's beep

A CA555, as an oscillator, with 390K and 470K to 1.8nF. Its RESET is Q, through 4K7 and with 2.2uF to ground, so it goes on for about 19ms after Q. Q also pulls up its control voltage, through a diode, with 10uF there. So the frequency starts at about 600Hz and falls to 492, in some 60ms. It goes to the speaker through 4.7uF, which leaves only a click at each change.
