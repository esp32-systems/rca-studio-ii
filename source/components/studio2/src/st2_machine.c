// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      st2_machine.c
//      Purpose :   The consoles' memory, ports, video timing and time
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//              Studio II               Studio III              Visicom COM-100
//
//      0000    ROM                     ROM                     ROM
//      0400    Games, or a cartridge   Games, or a cartridge   ROM
//      0800    RAM, 512 bytes          RAM, 512 bytes          Cartridge, to 0FFF
//      0B00    -                       Colour RAM, 64 bytes    Cartridge
//      0C00    RAM, or a cartridge     ROM, or a cartridge     Cartridge
//      1000    RAM again, every 1K     RAM again, every 1K     RAM, 512 bytes, and 256 at 1300, again every 1K
//
//      INP 1   The display on          The display on          -
//      OUT 1   -                       The next background     The display on
//      OUT 2   Which key EF3 (the left keypad) and EF4 (the right) are to be
//      INP 4   -                       The display off         -
//      OUT 4   -                       The tone                -
//
//      The memory is 256 pages, each of which has where it is read, and where it is written. A cartridge takes the place of the games that
//      are built in, all of them, and then of anything else where it has a page of its own.
//
//      The video chip asks for an interrupt two lines before the picture, and in each line of it takes 8 bytes from where R0 points, by DMA.
//      A line is 14 machine cycles. Those 8 and three instructions are just that, so the interrupt routine can set R0 between lines, to
//      have each row of the picture as many times as it wants. For this to work the CPU has to be in step with the chip. The chip does it :
//      its line is a cycle shorter if the CPU isn't executing when it starts. So this has to have the time right, to the cycle :
//
//          cycle 0     The interrupt is asked for, or EF1 changes. If the CPU is fetching, cycle 1 is left out
//          cycle 2     DMA is asked for. The CPU finishes its instruction first
//          cycle 10    It isn't any more
//
//      EF1 is asserted in the four lines before the picture, and in its last four.
//
//      With turbo the CPU has more cycles, but only in the lines that aren't in the picture, and the machine's time stands still for them.
//

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "common_module.h"
#include "st2_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGE            (256)
#define PAGES           (256)
#define RAM_PAGES       (4)                                                         // The Visicom's third is the last of these.
#define COLOURS         (64)
#define COLOUR_PAGE     (0x0B)
#define DMA_START       (2)                                                         // Cycles of a line
#define DMA_END         (10)
#define SETUP_LINES     (2)                                                         // From the interrupt to the picture
#define FLAG_LINES      (4)                                                         // EF1's
#define TURBO_MOST      (64)

static const MCHMODEL models[MODELS] = {
    { "Studio II","studio2.rom",0x800,1760000,262,80,128,144,8,false },
    { "Studio III","studio3_ntsc.bin",0x1000,1760000,262,80,128,144,8,true },
    { "Studio III PAL","studio3_pal.bin",0x1000,1750000,312,76,192,240,24,true },
    { "Visicom COM-100","visicom.rom",0x800,3579545 / 2,262,80,128,144,8,false }
};

static uint8_t *roms[MODELS];
static uint8_t *ram;
static uint8_t *readPage[PAGES],*writePage[PAGES];
static uint8_t nothing[PAGE],dump[PAGE];                                            // Read, and written, where there is nothing
static int model = MODEL_II;
static const MCHMODEL *this = &models[MODEL_II];

static bool isOn = false;                                                           // The display
static bool hasColours = false;                                                     // The colour RAM has been written to. Until it is they are all white
static int background = 0;                                                          // 0-3 : blue, black, green, red
static uint8_t tone = 0;
static bool drawing = false,drawAll = false;
static int line = 0;
static uint32_t resets = 0;
static int64_t frameStart = 0,lineStart = 0;                                        // The machine's time
static int64_t offset = 0;                                                          // Take this from the CPU's cycles to get it
static int64_t latest = INT64_MAX;                                                  // but it isn't after this (turbo)
static int turboRate = 1;                                                           // The CPU's cycles in each of the machine's
static bool turbo = false;

int64_t MCHClock(void) { return frameStart; }
int64_t KEEPINRAM(MCHNow)(void) {
    const int64_t now = (int64_t)(cpu1802.totalCycles + cpu1802.elapsed) - offset;
    return (now < latest) ? now : latest;
}
const MCHMODEL *MCHModel(int n) { return &models[n]; }
const MCHMODEL *MCHThis(void) { return this; }
int MCHGetModel(void) { return model; }
bool MCHHasROM(int n) { return roms[n] != NULL; }
int MCHFrameTime(void) { return (int)((int64_t)this->lines * MCH_LINE * MCH_CLOCKS * 1000000 / this->clock); }

// *******************************************************************************************
//
//                                           Memory
//
// *******************************************************************************************

static void _SetPages(int from,int to,uint8_t *memory,bool isRAM) {
    for (int p = from;p <= to;p++,memory += PAGE) { readPage[p] = memory;writePage[p] = isRAM ? memory : dump; }
}

/**
 * @brief      Work out what is where.
 */
static void _MakeMap(void) {
    const bool isVisicom = model == MODEL_VISICOM,hasCartridge = CARIsIn();
    for (int p = 0;p < PAGES;p++) { readPage[p] = nothing;writePage[p] = dump; }
    if (roms[model] != NULL) {
        _SetPages(0x00,(hasCartridge && !isVisicom) ? 0x03 : 0x07,roms[model],false);
        if (this->hasColour && !hasCartridge) _SetPages(0x0C,0x0F,roms[model] + 0x0C00,false);
    }
    const int first = isVisicom ? 0x10 : 0x08;
    for (int p = first;p < PAGES;p++) {
        if (p > 0x0B && p < 0x10 && this->hasColour) continue;
        if ((p & 3) < 2 || (isVisicom && (p & 3) == 3)) _SetPages(p,p,ram + (p & 3) * PAGE,true);
    }
    if (this->hasColour) readPage[COLOUR_PAGE] = ram + 2 * PAGE;                    // (Writing there is _WriteColour's.)
    for (int p = 0;p < PAGES;p++) if (CARPage(p) != NULL) { readPage[p] = CARPage(p);writePage[p] = dump; }
}

static void KEEPINRAM(_WriteColour)(uint16_t a,uint8_t data) {
    a &= COLOURS - 1;
    for (int i = 0;i < PAGE;i += COLOURS) ram[2 * PAGE + i + a] = data;             // It is there four times.
    hasColours = true;
}

static inline __attribute__((always_inline)) void _Write(uint16_t a,uint8_t data) {
    if ((a >> 8) == COLOUR_PAGE && this->hasColour) _WriteColour(a,data); else writePage[a >> 8][a & 255] = data;
}

uint8_t MCHPeek(uint16_t a) { return readPage[a >> 8][a & 255]; }
void MCHPoke(uint16_t a,uint8_t data) {
    if ((a >> 8) == COLOUR_PAGE && this->hasColour) _WriteColour(a,data);
    else if (readPage[a >> 8] != nothing) readPage[a >> 8][a & 255] = data;
}

// *******************************************************************************************
//
//                                          The ports
//
// *******************************************************************************************

static void KEEPINRAM(_Out)(int port,uint8_t data) {
    if (port == 2) KEYSelect(data);
    if (port == 1 && model == MODEL_VISICOM) isOn = true;
    if (port == 1 && this->hasColour) { background = (background + 1) & 3;isOn = true; }
    if (port == 4 && this->hasColour) { tone = data;AUDWrite(SOUND_LATCH,data,MCHNow()); }
}

static uint8_t KEEPINRAM(_In)(int port) {
    if (port == 1 && model != MODEL_VISICOM) isOn = true;
    if (port == 4 && this->hasColour) { isOn = false;CPUSetInterrupt(false); }
    return 0xFF;                                                                    // Nothing can be read.
}

// *******************************************************************************************
//
//                                         The CDP1802
//
// *******************************************************************************************

#define CPU_READ(a)         (readPage[(uint16_t)(a) >> 8][(a) & 255])
#define CPU_WRITE(a,d)      _Write(a,d)
#define CPU_INPUT(p)        _In(p)
#define CPU_OUTPUT(p,d,a)   _Out(p,d)
#define CPU_SETQ(q)         AUDWrite(SOUND_Q,q,MCHNow())
#include "cpu_execute.h"

#ifdef CPU_DEBUGGER
static void _DebugInfo(int item,const char **name,char *value) {
    static const char *names[] = { "LN","ON","BG","TN","KEY" };
    const int values[] = { line,isOn,background,tone,KEYSelected() };
    if (item > 4) return;
    *name = names[item];
    sprintf(value,(item == 0) ? "%3d" : "%02X",values[item]);
}
#endif

// *******************************************************************************************
//
//                                     Starting, and reset
//
// *******************************************************************************************

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    uint8_t *p = heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    return (p != NULL) ? p : heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

bool MCHInitialise(void) {
    ram = _Allocate(RAM_PAGES * PAGE);
    if (ram == NULL) return false;
    memset(nothing,0xFF,PAGE);
    _MakeMap();
    #ifdef CPU_DEBUGGER
    static const DBGMACHINE machine = { MCHPeek,CPURun,CPUStep,MCHReset,_DebugInfo };
    DBGSetMachine(&machine);
    #endif
    return VIDInitialise();
}

void MCHSetROM(int n,const uint8_t *data) {
    if (data == NULL || (roms[n] == NULL && (roms[n] = _Allocate(models[n].size)) == NULL)) return;
    memcpy(roms[n],data,models[n].size);
}

bool MCHSetModel(int n) {
    if (roms[n] == NULL) return false;
    model = n;this = &models[n];
    VIDSetShape(n == MODEL_III_PAL);
    return true;
}

/**
 * @brief      The CLEAR key : it resets the CPU and the video chip. The RAM is as it was.
 */
void MCHClear(void) {
    const int64_t now = MCHNow();                                                   // (The machine's goes on, though the CPU's starts again.)
    resets++;
    CPUReset();CPUSetInterrupt(false);CPUSetEF(CPU_EF1,false);
    frameStart = lineStart = now;offset = -now;latest = INT64_MAX;
    isOn = false;
    AUDWrite(SOUND_RESET,this->hasColour,now);
    KEYReset();
}

void MCHReset(void) {
    memset(ram,0,RAM_PAGES * PAGE);
    background = tone = 0;hasColours = false;
    _MakeMap();
    MCHClear();
    VIDRedraw();
}

void MCHSetTurbo(bool on) { turbo = on;turboRate = 1; }
bool MCHGetTurbo(void) { return turbo; }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  Microseconds that the frame took
 * @param[in]  most   What it can take
 */
void MCHAdjustTurbo(int taken,int most) {
    if (!turbo || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < 1) ? 1 : (better > TURBO_MOST) ? TURBO_MOST : better;
}

// *******************************************************************************************
//
//                                           A frame
//
// *******************************************************************************************

/**
 * @brief      Run the CPU to a time. It can take several goes, as the debugger may stop it.
 *
 * @return     false if it was reset on the way, or it is all being closed.
 */
static bool KEEPINRAM(_RunTo)(int64_t time) {
    const uint32_t before = resets;
    const uint64_t until = time + offset;
    while (cpu1802.totalCycles < until) {
        #ifdef CPU_DEBUGGER
        DBGExecute(until);
        if (!COMAppRunning()) return false;
        #else
        CPURun(until);
        #endif
        if (resets != before) return false;
    }
    return true;
}

static uint8_t _Background(void) {
    if (model == MODEL_VISICOM) return COLOUR_VISICOM;
    return (this->hasColour && isOn) ? COLOUR_BACK + background : COLOUR_BLACK;
}

static void KEEPINRAM(_StartLine)(MCHLINE *job,int row) {
    memset(job,0,sizeof(MCHLINE));
    job->row = row;job->back = _Background();job->all = drawAll;
}

/**
 * @brief      The DMA, once the CPU is ready for it.
 *
 * @param[in]  end  When the chip stops asking. If the CPU is late there are fewer than 8 bytes, further right.
 */
static void KEEPINRAM(_SendLine)(MCHLINE *job,int64_t end) {
    const int64_t now = (int64_t)cpu1802.totalCycles - offset;
    int count = (int)(end - now);
    if (count <= 0) return;
    if (count > MCH_BYTES) count = MCH_BYTES;
    for (int i = MCH_BYTES - count;i < MCH_BYTES;i++) {
        const uint16_t a = cpu1802.r[0]++;
        job->colours[i] = COLOUR_WHITE;
        if (model == MODEL_VISICOM) {
            job->pixels[i] = ram[PAGE + (a & 255)];job->second[i] = ram[3 * PAGE + (a & 255)];
        } else {
            job->pixels[i] = CPU_READ(a);
            if (hasColours) job->colours[i] = ram[2 * PAGE + (((a & 0xE0) >> 2) | (a & 7))] & 7;
        }
    }
    cpu1802.totalCycles += count;cpu1802.idle = false;
}

/**
 * @brief      A line.
 *
 * @return     false if there was a reset.
 */
static bool KEEPINRAM(_Line)(void) {
    const int64_t start = lineStart;
    const int row = line - this->first;                                             // Of the picture
    const bool isPicture = row >= 0 && row < this->height;
    if (!_RunTo(start)) return false;
    const bool isFetch = (int64_t)cpu1802.totalCycles - offset == start && !cpu1802.idle;
    const int64_t zero = start - (isFetch ? 1 : 0);                                 // When it would have started, as it is a cycle short
    CPUSetEF(CPU_EF1,(row >= -FLAG_LINES && row < 0) || (row >= this->height - FLAG_LINES && row < this->height));
    if (row == -SETUP_LINES && isOn) {
        if (!_RunTo(start + 1)) return false;
        CPUSetInterrupt(true);
    }
    if (row == 0) CPUSetInterrupt(false);
    if (isPicture) {
        MCHLINE job;
        if (!_RunTo(zero + DMA_START + 1)) return false;
        if (drawing) _StartLine(&job,row + this->above);
        if (isOn) {
            MCHLINE unseen;
            _SendLine(drawing ? &job : &unseen,zero + DMA_END + 1);
        }
        if (drawing) VIDLine(&job);
    }
    lineStart = zero + MCH_LINE;
    if (turbo && turboRate > 1 && (row < -SETUP_LINES || row >= this->height)) {
        const int extra = (turboRate - 1) * MCH_LINE;
        latest = lineStart;
        if (!_RunTo(lineStart + extra)) return false;
        latest = INT64_MAX;offset += extra;
    }
    return true;
}

/**
 * @brief      What is above and below the picture.
 */
static void _DrawRest(void) {
    MCHLINE job;
    for (int row = 0;row < this->rows;row++) {
        if (row == this->above) row += this->height;
        if (row < this->rows) { _StartLine(&job,row);VIDLine(&job); }
    }
    VIDEnd();
}

void KEEPINRAM(MCHRunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    const uint64_t before = cpu1802.totalCycles;
    drawing = draw;
    drawAll = draw && VIDStart();
    KEYUpdate();
    for (line = 0;line < this->lines;line++) if (!_Line()) { line = 0;return; }
    if (draw) _DrawRest();
    frameStart = lineStart;
    AUDAdvance(frameStart);
    MCHGetStatistics()->cycles += cpu1802.totalCycles - before;
}
