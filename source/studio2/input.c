// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself, gamepads, and starting a cartridge
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Esc        Turn it off and on
//      Ctrl-F12        Turbo
//      Delete          The CLEAR key. Backspace is too
//
//      A gamepad is the keys that games use of a keypad : up 2, down 8, left 4, right 6 (and 1, 3, 7 and 9
//      between them), and its bottom button 5, right 0, left 1 and top 3. Start is CLEAR.
//

#include "studio2.h"
#include "st2_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define DEAD            (64)                                                        // A stick this near its middle is there

static volatile bool resetWanted = false,clearWanted = false,turboWanted = false;
static const char *problem = "";

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    #endif
    if (code == KEY_DELETE || code == KEY_BACKSPACE) clearWanted = true;
    if (code == KEY_ESC && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }
void INPRestart(void) { MCHReset(); }
const char *INPProblem(void) { return problem; }

bool INPStartFile(const char *name) {
    const char *p = CARInsert(name);
    problem = (p == NULL) ? "" : p;
    if (p != NULL) { LOG("%s : %s",name,p);return false; }
    if (name[0] != '\0') LOG("Cartridge : %s",CARTitle());
    INPRestart();
    return true;
}

static uint16_t _Gamepad(const HIDGAMEPAD *p) {
    if (p == NULL || !p->connected) return 0;
    const int x = (p->dx != 0) ? p->dx * 128 : p->lx,y = (p->dy != 0) ? p->dy * 128 : p->ly;
    const int key = 5 + ((y < -DEAD) ? -3 : (y > DEAD) ? 3 : 0) + ((x < -DEAD) ? -1 : (x > DEAD) ? 1 : 0);
    return ((key != 5) ? 1 << key : 0) |
           ((p->buttons & HIDPAD_A) ? 1 << 5 : 0) | ((p->buttons & HIDPAD_B) ? 1 << 0 : 0) | ((p->buttons & HIDPAD_X) ? 1 << 1 : 0) |
           ((p->buttons & HIDPAD_Y) ? 1 << 3 : 0);
}

void INPUpdate(void) {
    static bool wasStart = false;
    bool isStart = false;
    for (int i = 0;i < PADS;i++) {
        const HIDGAMEPAD *p = HIDReadGamepad(i);
        KEYSetGamepad(i,_Gamepad(p));
        if (p != NULL && p->connected && (p->buttons & HIDPAD_MENU)) isStart = true;
    }
    if (isStart && !wasStart) clearWanted = true;
    wasStart = isStart;
    if (clearWanted) { clearWanted = false;MCHClear(); }
    if (turboWanted) { turboWanted = false;MCHSetTurbo(!MCHGetTurbo()); }
    if (resetWanted) { resetWanted = false;INPRestart(); }
}
