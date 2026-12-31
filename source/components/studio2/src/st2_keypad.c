// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      st2_keypad.c
//      Purpose :   The two keypads
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      OUT 2 chooses a key, 0 to 9. EF3 is then whether that is down on the left keypad (A), and EF4 on the right (B).
//
//      Each is a block of the keyboard, by where its keys are and not what is on them, laid out as the real one was. The right one is
//      the numeric keypad too, also by where they are :
//
//          Left            Right                       Keys
//
//          1 2 3           7 8 9       7 8 9           1 2 3
//          Q W E           U I O       4 5 6           4 5 6
//          A S D           J K L       1 2 3           7 8 9
//            X               ,         0                 0
//
//      Gamepads (input.c), control.py and -hold can hold keys as well. (From the Studio IV emulator's st4_keypad.c.)
//

#include <stdio.h>
#include "common_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "st2_module.h"

#define MOST_HOLDS      (32)

static const uint8_t keyCodes[PADS][PAD_KEYS] = {
    { KEY_X,KEY_1,KEY_2,KEY_3,KEY_Q,KEY_W,KEY_E,KEY_A,KEY_S,KEY_D },
    { KEY_COMMA,KEY_7,KEY_8,KEY_9,KEY_U,KEY_I,KEY_O,KEY_J,KEY_K,KEY_L }
};
static const uint8_t numericCodes[PAD_KEYS] = { KEY_KP0,KEY_KP7,KEY_KP8,KEY_KP9,KEY_KP4,KEY_KP5,KEY_KP6,KEY_KP1,KEY_KP2,KEY_KP3 };

typedef struct { int pad;uint16_t keys;int from,to; } HOLD;                         // Milliseconds

static HOLD holds[MOST_HOLDS];
static int holdCount = 0;
static int selected = 0;                                                            // The key that OUT 2 chose
static uint16_t down[PADS],held[PADS],gamepad[PADS];                                // Bit 0 is key 0.
static int swap = 0;

static void KEEPINRAM(_SetFlags)(void) {
    CPUSetEF(CPU_EF3,(down[PAD_LEFT] >> selected) & 1);
    CPUSetEF(CPU_EF4,(down[PAD_RIGHT] >> selected) & 1);
}

void KEEPINRAM(KEYSelect)(uint8_t value) { selected = value & 15;_SetFlags(); }
int KEYSelected(void) { return selected; }
void KEYReset(void) { KEYSelect(0); }
void KEYHold(int pad,uint16_t keys) { held[pad] = keys; }
void KEYSetGamepad(int n,uint16_t keys) { gamepad[n] = keys; }
void KEYSetSwap(int on) { swap = on; }
int KEYGetSwap(void) { return swap; }

bool KEYAddHold(const char *spec) {
    char side;
    unsigned key,from,to;
    if (holdCount == MOST_HOLDS || sscanf(spec,"%c%u@%u-%u",&side,&key,&from,&to) != 4) return false;
    side |= 0x20;
    if ((side != 'l' && side != 'r') || key >= PAD_KEYS || to <= from) return false;
    holds[holdCount++] = (HOLD){ (side == 'r') ? PAD_RIGHT : PAD_LEFT,1 << key,from,to };
    return true;
}

void KEYUpdate(void) {
    const int now = (int)(MCHClock() * MCH_CLOCKS * 1000 / MCHThis()->clock);
    for (int pad = 0;pad < PADS;pad++) {
        uint16_t keys = held[pad] | gamepad[pad ^ swap];
        for (int i = 0;i < PAD_KEYS;i++) {
            if (KBDIsUSBKeyDown(keyCodes[pad][i]) || (pad == PAD_RIGHT && KBDIsUSBKeyDown(numericCodes[i]))) keys |= 1 << i;
        }
        for (int i = 0;i < holdCount;i++) if (holds[i].pad == pad && now >= holds[i].from && now < holds[i].to) keys |= holds[i].keys;
        down[pad] = keys;
    }
    _SetFlags();
}
