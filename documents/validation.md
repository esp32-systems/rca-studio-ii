# What was tried

31st December 2026, on the PC unless it says otherwise. No real one was there to compare it with.

## The tests

`python3 source/tests/studio2/run.py` : 68 checks, none wrong, for all four consoles. `development/tests.md` says what they are.

## Against MAME

MAME 0.289 doesn't keep the CDP1802 in step with the video chip, and shows most of these pictures wrongly, so its picture memory was compared, not the picture. A key was held in both, and each was run for 6 seconds.

| | The same, of | Those that differ |
| --- | --- | --- |
| Studio II | 20 of 34 | RCA's demonstration, Fifteen and Invaders most. They move, or are random |
| Studio III PAL | 7 of 19 | The same, by up to 12% ; but for Color Runs |
| Visicom | 0 of 7 | All are its own bowling, with the ball in another place |

Color Runs, a demonstration, was filled in here and empty in MAME. Why isn't known. Its picture looks right here : bars of colour.

## Programs

Each was started, with 1, then 2 and then 5 pressed, and its picture looked at.

| | |
| --- | --- |
| The games that are built in | The Studio II's and Visicom's |
| RCA's Studio II cartridges | 11 |
| Those by others, for the Studio II | 15, with Hockey, Space Invaders and Combat |
| Studio III cartridges | 13, and one by others |
| From the Sarnoff collection | 11, with three of colour, which are in all eight |
| Visicom | 6. Each starts with its own numbers : Space Command with 0 or 5 |

Baseball, Biorhythm, Grand Pack, Game Pack and the Studio II 5 game set showed an empty screen or a dot with those keys, and the same in MAME.

The tester cartridge for the Studio III starts, but MAME can't read its file, and it wasn't gone into.

## On the board

All four consoles at full speed, with every field drawn : 60.2 a second, and 50.2 on the European one. It takes about 6% of core 0, and flat out it is 20 times real speed. Space Invaders, the Visicom's road game, the menu and the debugger were seen. The owner tried it there, and it seemed fine.

## On Windows

It was run with Wine. A game of each console had the same picture as on Linux, dot for dot. GitHub starts it on Windows itself.

## The sound

It was measured, not listened to. The Studio II's beep falls from 571Hz to 492, as its circuit should. The Studio III's tone is right for three numbers, to 1%.
