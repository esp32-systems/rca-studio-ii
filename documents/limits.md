# What it doesn't do

- **No real one was here to compare it with.** It is made from what the ROMs do, the chips' data, and other emulators' notes : `development/hardware.md`.
- **The colours are plain ones.** Which colour each number is, is known, but not how it looked on a television. The Visicom's are from a photograph of one, by way of MAME.
- **The Visicom's beep is the Studio II's**, as nothing says what its own was.
- How loud the beep is against the tone is a guess, and so is what a television's speaker did to it.
- The European Studio III's picture starts where Emma 02 has it. MAME starts it 16 lines sooner, which makes no difference to a program.
- What isn't used reads as `FF`. A real one may have had whatever was last on the wires.
- Memory is all zeros when it is turned on, and a real one's wasn't.
- The versions of these consoles by other makers, which differ in their case and in the name on it, aren't in the list.
- **A program with 3 cycle instructions (long branches, long skips and `NOP`) can make the whole picture flash.** That is what a real one does. They put the CDP1802 out of step with the video chip, so the interrupt routine doesn't set R0 in time. The versions of Hockey and Combat from 2000 do it, which are the ones in Emma 02 and TOSEC. Emma 02 puts the CPU in step itself, so there they don't. Those in `software` are later, and have none.
- The 40th anniversary multi-cartridge doesn't work, as it has hardware of its own.
