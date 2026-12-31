// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      st2_module.h
//      Purpose :   The RCA Studio II and its relatives, interface
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#ifndef RUNTIME
#include "sdkconfig.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include "cpu1802_module.h"

enum { MODEL_II,MODEL_III,MODEL_III_PAL,MODEL_VISICOM,MODELS };

typedef struct {
    const char *name;
    const char *file;                                                               // Its ROM
    int size;
    int clock;                                                                      // The CPU's and the video chip's, Hz
    int lines;                                                                      // In a field
    int first,height;                                                               // Of the picture : the line it starts on, and its lines
    int rows,above;                                                                 // Lines that are shown, and those above the picture
    bool hasColour;                                                                 // The CDP1862 or CDP1864, with its colour RAM and its tone
} MCHMODEL;

#define MCH_CLOCKS      (8)                                                         // In a machine cycle
#define MCH_LINE        (14)                                                        // Machine cycles in a line
#define MCH_BYTES       (8)                                                         // In a line : 64 pixels
#define MCH_ROWS        (240)                                                       // The most that any of them shows
#define MCH_NORMAL      (100)                                                       // Speeds are percentages
#define MCH_MAX_SPEED   (1600)
#define MCH_MIN_SPEED   (25)
#define ROM_MOST        (0x1000)
#define ROM_DIRECTORY   "rca-studio-ii"

//
//      A line to be drawn. Its colours are numbers in st2_video.c's table.
//
#define COLOUR_WHITE    (7)                                                         // 0-7 : bit 0 is red, bit 1 blue and bit 2 green
#define COLOUR_BACK     (8)                                                         // 8-11 : the CDP1862's and CDP1864's backgrounds, in the order that OUT 1 has them
#define COLOUR_BLACK    (9)                                                         // (which is one of them)
#define COLOUR_VISICOM  (12)                                                        // 12-15 : the Visicom's four
typedef struct {
    uint8_t row;                                                                    // 0-239
    uint8_t back;                                                                   // The background. With COLOUR_VISICOM the pixels are of two bits.
    bool all;                                                                       // Draw it even if it is the same
    uint8_t pixels[MCH_BYTES];                                                      // Bit 7 is on the left.
    uint8_t second[MCH_BYTES];                                                      // The Visicom's other plane
    uint8_t colours[MCH_BYTES];                                                     // Of each byte's pixels
} MCHLINE;

typedef struct {
    uint64_t cycles,busy;                                                           // Machine cycles, and microseconds
    uint32_t frames,drawn;
} MCHSTATISTICS;

//      st2_machine.c
bool MCHInitialise(void);                                                           // false if there isn't enough memory
void MCHSetROM(int model,const uint8_t *data);                                      // NULL : there isn't one
bool MCHHasROM(int model);
bool MCHSetModel(int model);                                                        // Then reset it. false if it has no ROM
int MCHGetModel(void);
const MCHMODEL *MCHModel(int model);
const MCHMODEL *MCHThis(void);                                                      // The one that it is
void MCHReset(void);                                                                // Turn it off, and on
void MCHClear(void);                                                                // The CLEAR key
void MCHSetTurbo(bool on);                                                          // The CPU has all the time there is
bool MCHGetTurbo(void);
void MCHAdjustTurbo(int taken,int most);                                            // After a frame, microseconds
void MCHRunFrame(bool draw);
int64_t MCHClock(void);                                                             // Machine cycles since the start, at the frame's start
int64_t MCHNow(void);                                                               // and now
int MCHFrameTime(void);                                                             // Microseconds
uint8_t MCHPeek(uint16_t address);                                                  // As the CPU sees it
void MCHPoke(uint16_t address,uint8_t data);                                        // Any of it, the ROM too
//      st2_run.c
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int percent);                                                      // 0 is flat out
int MCHGetSpeed(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
MCHSTATISTICS *MCHGetStatistics(void);
//      st2_video.c
bool VIDInitialise(void);
void VIDSetShape(bool isPAL);                                                       // How big the pixels are
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
bool VIDStart(void);                                                                // A frame : true if all of it is to be drawn
void VIDLine(const MCHLINE *l);
void VIDEnd(void);
//      st2_sound.c
enum { SOUND_LATCH,SOUND_Q,SOUND_RESET };                                           // OUT 4 ; Q ; silence, and 1 if it has the tone latch
bool AUDInitialise(int sampleRate);
void AUDWrite(int what,uint8_t data,int64_t now);
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
void AUDSetOn(int on);                                                              // The menu's "Sound"
int AUDGetOn(void);
//      st2_cartridge.c
#define CART_HEADER     (256)
#define CART_TITLE      (33)
#define CART_PAGES      (64)                                                        // The most that a file has, and the header has room for
#define CART_MOST       (CART_HEADER + CART_PAGES * 256)
const char *CARCheckHeader(const uint8_t *header,int32_t fileSize,char *title);     // NULL, or what is wrong. fileSize -1 : it isn't known
const char *CARInsert(const char *name);                                            // On the storage, "" for none. Then the machine is to be reset
const char *CARInsertData(const char *name,const uint8_t *data,int32_t size);       // Or one that has been read
uint8_t *CARPage(int page);                                                         // What is in 256 bytes of the memory, or NULL
bool CARIsIn(void);
const char *CARWhere(void);                                                         // Its file, or ""
const char *CARTitle(void);
//      st2_keypad.c
enum { PAD_LEFT = 0,PAD_RIGHT = 1,PADS = 2 };
#define PAD_KEYS        (10)
void KEYReset(void);
void KEYUpdate(void);                                                               // Once a frame
void KEYSelect(uint8_t value);                                                      // OUT 2
int KEYSelected(void);
void KEYHold(int pad,uint16_t keys);                                                // From control.py : bit 0 is key 0
bool KEYAddHold(const char *spec);                                                  // -hold L5@1000-2000 : milliseconds. false if it isn't understood
void KEYSetGamepad(int n,uint16_t keys);                                            // What a gamepad has down
void KEYSetSwap(int on);                                                            // The first gamepad is the right keypad
int KEYGetSwap(void);
