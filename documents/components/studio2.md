# components/studio2 : the consoles

`st2_machine.c` has the memory, the ports, and the field, a line at a time. The CDP1802 is built in it. `models` has what differs between the consoles : the clock, the lines, and whether there is colour.

**Memory** is 256 pages, each of which has where it is read and where it is written. `_MakeMap()` sets them, for the console and the cartridge. One that can't be written goes to a spare page.

**The time matters here.** The video chip and the CPU have to be in step, or the picture tears, and it is the chip that does it, by making a line a cycle shorter. `_Line()` runs the CPU to each of the times in a line when something happens, looks at whether it is fetching, and takes the DMA's cycles from it. The top of the file has it all.

`st2_run.c` keeps it in time : a frame at a time, by the clock, at the speed that was chosen.

## The picture : `st2_video.c`

Each line of 8 bytes, with their colours, goes in a queue to core 1, which makes them pixels. They are 17 x 5 of the display's, or 13 x 3 on the European one, which has more lines. A line that hasn't changed isn't drawn.

## The sound : `st2_sound.c`

Each change of the tone and of Q goes in a queue to core 1, with its time in clocks. The Studio III's is a square wave. The Studio II's is a 555, and its four capacitors are worked out four times a sample.

## The keypads : `st2_keypad.c`

Keys go by where they are on the keyboard. Gamepads, `control.py` and `-hold` press the same 20 keys.

## Cartridges : `st2_cartridge.c`

The file is checked before the old one is taken out. `../st2format.md` has the format.
