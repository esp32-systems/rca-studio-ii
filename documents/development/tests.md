# The tests

`python3 source/tests/studio2/run.py` needs `build/studio2`, and nothing else. It takes about 6 seconds, and GitHub runs it too.

**It makes ROMs of its own**, which are small CDP1802 programs, and has nothing of RCA's. With them, for each console :

- What memory can be read and written, and where it is there again.
- Good, short and plain cartridges, what they take the place of, and that a Visicom's changes the console.
- Every pixel of a picture, with its colours, shown by an interrupt routine that only works if the times are right.
- The interrupts in a second.
- Every key of both keypads.
- The beep's pitch at the start and the end, and how long it goes on, and the tone's.

`python3 source/tests/mame/compare.py <console> <cartridge or directory>` compares the memory of a cartridge's picture with MAME's. It needs MAME, and the real ROMs.

`make -C source/components/cpu1802/test` : the CDP1802, 3.2 million checks.
