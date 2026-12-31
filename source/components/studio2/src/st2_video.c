// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      st2_video.c
//      Purpose :   Turning lines into the picture, on core 1
//      Date :      31st December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine queues each line as it is sent, then those around them. A task on core 1 makes the display's lines from them.
//      The PC does it at once. A line the same as it was in the last frame isn't drawn.
//
//      A television shows 240 lines of an American picture, and 288 of a European one, across which there are about 93 of these pixels. The
//      128 lines or 192 that are used don't fill it, so this shows only some of what is around them : 144 lines, each 5 of the
//      display's, with pixels 17 wide, or 240 of 3 with pixels of 13. Those are the shapes that they were, to 2%. The background goes
//      on to the edges of the display.
//
//      (The queue is from sam-coupe's sam_video.c.)
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "st2_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define PIXELS          (MCH_BYTES * 8)
#define NTSC_X          (17)
#define NTSC_Y          (5)
#define PAL_X           (13)
#define PAL_Y           (3)

static volatile bool redraw = true;                                                 // The next frame, all of it
static MCHLINE *seen;                                                               // What is on the display
static int scaleX = NTSC_X,scaleY = NTSC_Y;

static const uint32_t colours[16] = {
    0x141414,0xFF0000,0x0000FF,0xFF00FF,0x00FF00,0xFFFF00,0x00FFFF,0xFFFFFF,        // Pixels
    0x000080,0x000000,0x008000,0x800000,                                            // Backgrounds
    0x004000,0xAFDFE4,0xB9C42F,0xEF454A                                             // The Visicom's
};

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

void VIDSetShape(bool isPAL) {
    VIDFlush();
    scaleX = isPAL ? PAL_X : NTSC_X;scaleY = isPAL ? PAL_Y : NTSC_Y;
    if (DSPGetFrameBuffer() != NULL) { DSPFillRect(0,0,DSP_WIDTH,DSP_HEIGHT,0);DSPFlush(0,DSP_HEIGHT); }
    redraw = true;
}

static inline uint8_t *_Fill(uint8_t *to,uint32_t colour,int count) {
    for (;count > 0;count--) { *to++ = colour;*to++ = colour >> 8;*to++ = colour >> 16; }
    return to;
}

/**
 * @brief      Draw a line, if it isn't what is there already. Pixels that are the same are done together.
 */
static void KEEPINRAM(_Do)(const MCHLINE *l) {
    MCHLINE *was = &seen[l->row];
    const bool same = was->back == l->back && memcmp(was->pixels,l->pixels,MCH_BYTES) == 0 &&
                      memcmp(was->second,l->second,MCH_BYTES) == 0 && memcmp(was->colours,l->colours,MCH_BYTES) == 0;
    if (same && !l->all) return;
    *was = *l;
    uint8_t *buffer = DSPRowBuffer(),*to = buffer;
    const int side = (DSP_WIDTH - PIXELS * scaleX) / 2;
    int now = l->back,count = side;                                                 // A colour, and how many of the display's pixels
    for (int x = 0;x < PIXELS;x++) {
        const int byte = x >> 3,shift = 7 - (x & 7);
        const int first = (l->pixels[byte] >> shift) & 1,second = (l->second[byte] >> shift) & 1;
        const int next = (l->back == COLOUR_VISICOM) ? COLOUR_VISICOM + first + second * 2 : first ? l->colours[byte] : l->back;
        if (next != now) { to = _Fill(to,colours[now],count);now = next;count = 0; }
        count += scaleX;
    }
    if (now != l->back) { to = _Fill(to,colours[now],count);count = 0; }
    _Fill(to,colours[l->back],count + DSP_WIDTH - side - PIXELS * scaleX);
    DSPRowOutput(buffer,0,DSP_WIDTH * DSP_BYTES_PER_PIXEL,l->row * scaleY,scaleY);
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
void VIDLine(const MCHLINE *l) { _Do(l); }
void VIDEnd(void) { }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS            (256)                                                       // More than a frame, and a power of 2
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static MCHLINE *jobs;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % JOBS]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

void KEEPINRAM(VIDLine)(const MCHLINE *l) {
    if (added - GET(taken) >= JOBS) { _Wake();while (added - GET(taken) >= JOBS) { } }
    memcpy(&jobs[added % JOBS],l,sizeof(MCHLINE));
    SET(added,added + 1);
    if (added - GET(taken) >= WAKE_AT) _Wake();
}

void VIDEnd(void) { _Wake(); }

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    jobs = _Allocate(JOBS * sizeof(MCHLINE));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

bool VIDInitialise(void) {
    seen = _Allocate(MCH_ROWS * sizeof(MCHLINE));
    return seen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }
bool VIDStart(void) { const bool all = redraw;if (all) redraw = false; return all; }
