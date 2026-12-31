# Sources

| Source | |
| --- | --- |
| The consoles' ROMs | How the hardware is used |
| MAME : `studio2.cpp`, `cdp1861.cpp`, `cdp1864.cpp`, `nl_studio2.cpp` | The memory and ports, the chips' times, the Visicom's colours, and the values of the parts of the Studio II's sound. Facts only : none of its code is used |
| Emma 02 | The same, and the Studio III's American version, the colours and the backgrounds. Facts only |
| The owner's Hockey, Space Invaders and Combat | Programs with an interrupt routine of their own |

`hardware.md` has what they said. Where they differ : MAME starts the CDP1864's picture at line 60 and Emma 02 at 76, which is what is here. MAME also has the Studio II's RAM under its ROM, for writing, and Emma 02 hasn't. Nor has this.

## Code from the owner's other projects

| | |
| --- | --- |
| `studio2` | The shape is `rca-studio-iv`'s `studio4`. The machine and the picture are new |
| `cpu1802`, and the others | From `rca-studio-iv` |
| `software` | The owner's own, from https://github.com/paulscottrobson/studio2-games, as it was on 22nd September 2026 |

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
